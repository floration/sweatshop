#version 460
#extension GL_GOOGLE_include_directive : require
// The cut lab's big stone, done properly. Every ray carries a single wavelength and its polarization (a Stokes vector).
// Its index comes from a Sellmeier curve, its absorption from bands, the light it finds from the spectrum of a real kind of lamp.
// The stone is convex, so a ray inside never branches: at each facet the part that gets out is added up exactly, and the rest goes on.
// Doubling crystals split it into an ordinary and an extraordinary ray, solved from the wave vectors, at every facet.
// The result is averaged with the frames before it for as long as the stone holds still.
// trace_ref.frag does the same in the plainest way. It is slow, and only there for the tests: the two have to agree.
// What makes this one quick: the room comes out of a map (room.frag) instead of being worked out at every facet, a pixel starts
// its next ray the moment one ends instead of waiting for its neighbors, and HAS leaves out whatever this stone does not need.
layout(constant_id = 0) const int HAS = 2303;  // see Renderer::needs
#define TABLED ((HAS & 1) != 0)
#define SPLITS ((HAS & 2) != 0)
#define POCKETS ((HAS & 4) != 0)
#define COATS ((HAS & 8) != 0)
#define SETTING ((HAS & 16) != 0)
#define INNARDS ((HAS & 32) != 0)
#define SOLIDS ((HAS & 64) != 0)
#define GROOVES ((HAS & 128) != 0)
#define FIXED ((HAS & 256) != 0)   // one stone, or several of the same cut
#define WALKS ((HAS & 768) == 768)
#define RODS ((HAS & 1280) == 1280)
#define ROUNDED ((HAS & 2048) != 0)
#include "common.glsl"
#include "optics.glsl"
#include "table.glsl"
layout(set = 1, binding = 0) uniform sampler2D prev;
layout(set = 1, binding = 1) uniform sampler2D table;   // the things around the stone as the camera sees them, with the light the stone throws on them
layout(set = 1, binding = 4) uniform sampler2D prevMom;
layout(set = 1, binding = 6) uniform sampler2D roomA;
layout(set = 1, binding = 7) uniform sampler2D roomB;
layout(push_constant) uniform PC { float weight, rays, seed; uint start; } pc;   // start: how many rays every pixel has had since the game began
layout(location = 0) out vec4 o;
layout(location = 1) out vec4 mom;   // a frame's brightness squared, the brightness, and the square of half the gap between its odd and its even rays: how much the frames disagree, or the rays within one, tells the smoothing how grainy this pixel is
layout(std140, set = 0, binding = 5) uniform FB { vec4 fac[96]; };   // the facets again, packed (see Renderer::facetL)
layout(std430, set = 0, binding = 6) readonly buffer WB { uint head[96]; uint wid[768]; uint guess[6144]; vec4 adj[768]; uint rods[24576]; };   // see struct Walk in render.h
int from_;   // the facet the ray left last
int cellOf(vec3 d) { vec3 a = d / (abs(d.x) + abs(d.y) + abs(d.z)); vec2 e = d.z >= 0. ? a.xy : (1. - abs(a.yx)) * vec2(a.x >= 0. ? 1. : -1., a.y >= 0. ? 1. : -1.); ivec2 c = clamp(ivec2((e * .5 + .5) * 16.), ivec2(0), ivec2(15)); return from_ * 256 + c.y * 16 + c.x; }
bool gDisc = true; vec4 sA, sB;
void spectra() {   // how strong each light in the room is at this wavelength. The map says how much of each there is in every direction
    sB = vec4(0); if (mode == 0) { sA = vec4(bw, planck(4200.)); sB = vec4(planck(6500.), planck(2850.), led(), 0.); }
    else if (mode == 1) { sA = vec4(bw, planck(5800.) * mix(1., pow(560. / lam, 3.4), .50)); sB = vec4(planck(6500.), planck(5500.), 0., 0.); }
    else if (mode == 2) sA = vec4(planck(1900.), 0., 0., 0.); else sA = vec4(uvLamp(), 1., 0., 0.);
}
float roomAt(vec3 d, vec3 eye) {
    if (mode == 5) return 1.; vec3 a = d / (abs(d.x) + abs(d.y) + abs(d.z)); vec2 e = d.y >= 0. ? a.xz : (1. - abs(a.zx)) * vec2(a.x >= 0. ? 1. : -1., a.z >= 0. ? 1. : -1.); e = e * .5 + .5;
    float c = dot(textureLod(roomA, e, 0.), sA); if (mode < 2) c += dot(textureLod(roomB, e, 0.), sB); return c * mix(1., .20, smoothstep(.93, .985, dot(d, eye)));
}
// what a ray finds once it is out: the room, or in the table view first of all whatever stands nearby
bool metalAt(vec3 p, vec3 d, out vec3 n, out vec4 col) {   // the setting, as the stone knows it, in the stone's own space: (rods, walls, bottom, top), its color, then the walls of a bezel (which way, how far, 1 if open there) and the rods (from and radius, to)
    int at = int(q.ex.w + .5); if (at == 0) return false; vec4 h = pl[at]; col = pl[at + 1]; float t = 1e9; int nc = int(h.x + .5), nw = int(h.y + .5); at += 2;
    if (nw > 0) { float t1 = 1e9; vec4 m = vec4(0); for (int i = 0; i < nw; i++) { vec4 w = pl[at + i]; float c = dot(w.xy, d.xy); if (c > 1e-5) { float s = (w.z - dot(w.xy, p.xy)) / c; if (s < t1) { t1 = s; m = w; } } } float z = p.z + d.z * t1; if (t1 > 1e-4 && m.w < .5 && z > h.z && z < h.w) { t = t1; n = vec3(-m.xy, 0.); } } at += nw;
    uint left = RODS ? rods[cellOf(d)] : 0u; for (int i = RODS ? -32 : 0;; i++) {   // all the rods, or only those that can be seen from this facet in this direction: bit k is for rods k, k + 32 and so on
        if (RODS) { i += 31; if (i < 0 || i >= nc) { if (left == 0u) break; i = findLSB(left); left &= left - 1u; if (i >= nc) continue; } } else if (i >= nc) break;
        vec4 a = pl[at + i * 2]; vec3 b = pl[at + i * 2 + 1].xyz, ba = b - a.xyz, o = p - a.xyz; float bb = dot(ba, ba), bd = dot(ba, d), bo = dot(ba, o), od = dot(o, d), A = max(bb - bd * bd, 1e-9), B = bb * od - bo * bd, C = bb * dot(o, o) - bo * bo - a.w * a.w * bb, D = B * B - A * C; if (D < 0.) continue;
        float s = (-B - sqrt(D)) / A, y = bo + s * bd; if (y > 0. && y < bb) { if (s > 1e-3 && s < t) { t = s; n = (o + d * s - ba * (y / bb)) / a.w; } continue; }
        vec3 oc = y <= 0. ? o : p - b; float e = dot(d, oc), f = e * e - dot(oc, oc) + a.w * a.w; if (f > 0.) { s = -e - sqrt(f); if (s > 1e-3 && s < t) { t = s; n = (oc + d * s) / a.w; } }
    }
    return t < 1e8;
}
float seen(vec3 p, vec3 dl, vec3 eye) {
    vec3 d = W(dl); if (!TABLED || u.tab.x < .5) { vec3 n; vec4 c; if (SETTING && mode != 5 && metalAt(p, dl, n, c)) return rgb(c.rgb) * (.92 * roomAt(W(reflect(dl, n)), eye) + .05 * glowLight()); return roomAt(d, eye); } vec3 X = center() + W(p) * q.info.w + d * 1e-3; Hit h = things(X, d); if (h.id == T_NONE) return .35 * roomAt(d, eye) + (gDisc ? lampDisc(d) : 0.); X += d * h.t;
    vec2 n; if (onScreen(X, h.n, n)) return rgb(max(texelFetch(table, ivec2((n * .5 + .5) * u.misc.yz), 0).rgb, 0.)); if (h.id == T_STEEL) return .3 * rgb(fillRGB); return rgb(max(lit(h.id, X, h.n, lampPoint(vec2(0)), true, u.tab.y < 1.5), 0.));
}
float opal(vec3 p, vec3 d) {   // Bragg's law: stacked beads reflect one narrow color, and it slides toward blue as the ray tilts
    vec3 c = floor(p * 6.2 + 1.3 * vec3(vnoise(p * 6.), vnoise(p * 6. + 9.), vnoise(p * 6. + 17.))), r = hash3(c + 2.); float k = abs(dot(d, normalize(r - .5)));
    return bell(lam, mix(470., 760., r.y) * sqrt(.45 + .55 * k * k), 17.) * smoothstep(.45, 1., fract(r.x * 7.3 + k * 1.7)) * 5.;
}
// what one straight leg picks up inside, and what it keeps
float bulk;   // what a plain stone soaks up, the same along the whole path
float leg(vec3 p, vec3 d, float t, int b, inout float keep) {
    if (!INNARDS) { keep = exp(-bulk * t); return 0.; }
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
    float r1 = rnd(), r2 = rnd() * 2. * PI; vec3 X = perp(n), h = normalize(sqrt(r1) * (cos(r2) * X + sin(r2) * cross(n, X)) + sqrt(1. - r1) * n); gDisc = false; float falls = min(seen(p, h, eye), 12.); gDisc = true; if (TABLED && u.tab.x > .5) falls += lampE() * lampSpec() * max(dot(W(n), u.lamp.xyz), 0.) / PI;
    vec2 a = amps(ci, sqrt(1. - (1. - ci * ci) / 2.4), 1., 1.55); float F = .5 * dot(a, a); vec3 alb = skin(p, ci);
    if (v > .5 && v < 1.5 && vnoise(p * 15. + 2.) > .83) return rgb(vec3(.74, .62, .34)) * R;
    if (silky()) { vec3 e = silk(p, d, n, rnd() * 2. * PI); if (dot(e, e) > .1) alb += 1.7 * alb * min(seen(p, keepOut(e, n), eye), 20.) / max(falls, .05); }
    if (v >= 2.5 && v < 3.5) { vec3 r = refract(d, n, 1. / 1.53); for (int i = 0; i < 6; i++) { vec3 x = (p + r * .030 * (float(i) + .4)) * (36. + 5. * float(i)), z = hash3(floor(x) + float(i) * 13.); if (length(fract(x) - .5 - (z.zxy - .5) * .4) < .32) { vec3 fn = normalize(n + (z.yzx - .5) * 1.7); vec3 e = reflect(d, fn); if (dot(e, n) > 0.) return F * R + (1. - F) * exp(-.12 * float(i)) * mix(.45, .93, smoothstep(540., 620., lam)) * seen(p, e, eye); } } }
    float L = (1. - F) * rgb(alb) * falls + F * R; if (mode == 4) L += rgb(q.gl.xyz) * .5; return L;
}
// The search for the next facet is half the work. Written out facet by facet, without a loop or a branch, every number of the stone sits
// at a place the compiler knows, and the card reads it for free along with the sum it is needed for. In eights, up to the 96 a stone may have
#define E8(F, i) F(i) F(i + 1) F(i + 2) F(i + 3) F(i + 4) F(i + 5) F(i + 6) F(i + 7)
#define EVERY(F) E8(F, 0) if (cnt > 8) { E8(F, 8) } if (cnt > 16) { E8(F, 16) } if (cnt > 24) { E8(F, 24) } if (cnt > 32) { E8(F, 32) } if (cnt > 40) { E8(F, 40) } if (cnt > 48) { E8(F, 48) } if (cnt > 56) { E8(F, 56) } if (cnt > 64) { E8(F, 64) } if (cnt > 72) { E8(F, 72) } if (cnt > 80) { E8(F, 80) } if (cnt > 88) { E8(F, 88) }
#define OUT_(i) { float dn = dot(fac[i].xyz, d), x = max(fac[i].w - dot(fac[i].xyz, p), 1e-6); bool c = dn * bx > bn * x; bx = c ? x : bx; bn = c ? dn : bn; hit = c ? i : hit; }
#define IN_(i) { float dn = dot(fac[i].xyz, d), x = fac[i].w - dot(fac[i].xyz, p), s = x / (abs(dn) < 1e-7 ? 1e-7 : dn); bool c = dn < 0. && s > t0; t0 = c ? s : t0; hit = c ? i : hit; t1 = dn > 0. ? min(t1, s) : t1; }
int enterQuick(vec3 p, vec3 d, out float t0) { if (!FIXED) return enter(p, d, t0); float t1 = 1e9; t0 = -1e9; int hit = -1; EVERY(IN_) return t0 > t1 ? -1 : hit; }
int walk(vec3 p, vec3 d, out float t) {
    int gi = cellOf(d), cur = int(guess[gi >> 2] >> ((gi & 3) * 8) & 255u); vec4 P = fac[cur]; float bn = dot(P.xyz, d), bx = max(P.w - dot(P.xyz, p), 1e-6);
    for (int s = 0; s < 40; s++) { const uint hd = head[cur]; const int o0 = int(hd >> 8), o1 = o0 + int(hd & 255u); int nx = -1; for (int j = o0; j < o1; j++) { P = adj[j]; float dn = dot(P.xyz, d), x = max(P.w - dot(P.xyz, p), 1e-6); bool b = dn * bx > bn * x; bx = b ? x : bx; bn = b ? dn : bn; nx = b ? j : nx; } if (nx < 0) break; cur = int(wid[nx]); }   // done once no neighbor comes sooner
    t = bx / max(bn, 1e-9); return bn > 0. ? cur : -1;
}
int leaveQuick(vec3 p, vec3 d, out float t) {   // leave() without a division for every facet
    if (WALKS) return walk(p, d, t);
    if (FIXED) { float bx = 1., bn = 1e-6; int hit = -1; EVERY(OUT_) t = bx / bn; return hit; }
    float bx = 1e9, bn = 1.; int hit = -1; for (int i = 0; i < cnt; i++) { vec4 P = pl[(base + i) * 2]; float dn = dot(P.xyz, d), x = P.w - dot(P.xyz, p); if (dn > 1e-6 && x * bn < bx * dn) { bx = x; bn = dn; hit = i; } } t = max(bx / bn, 0.); return hit;
}
vec4 twist(vec4 S, float w, float cin, float nn) {   // total reflection loses nothing, but turns one polarization against the other by 2 (atan(w / cin) - atan(w / (nn cin))). Worked out as one complex number, squared
    float c = nn * cin * cin + w * w, s = w * cin * (nn - 1.), l = 1. / max(c * c + s * s, 1e-20), C = (c * c - s * s) * l, Q = 2. * c * s * l; return vec4(S.xy, S.z * C - S.w * Q, S.z * Q + S.w * C);
}
// ---- one ray, a leg at a time
vec3 P_, D_, K_, X_, eye; vec4 S_; float L_, n_, scat; int b_;
bool enters(vec3 p, vec3 d, int first) {   // false: nothing of it goes on inside
    vec3 N = rounded(first, p, d, -1.); eye = W(-d); L_ = 0.; b_ = 0; from_ = first; if (SOLIDS && q.fx.x > float(FX_METAL) - .5) { L_ = solid(p, d, N, eye); return false; } if (COATS && backed(N)) { L_ = foil(max(-dot(d, N), 0.)) * seen(p, reflect(d, N), eye); return false; }
    n_ = index(); float ci = max(-dot(d, N), 1e-5); vec3 kt = d + N * ci + grooves(first), s = cross(d, N); float sl = length(s); s = sl > 1e-4 ? s / sl : perp(d); float c2 = 1. - dot(kt, kt) / (n_ * n_); if (c2 <= 0.) { L_ = seen(p, reflect(d, N), eye); return false; }
    vec2 R = edge(ci, sqrt(c2), 1., n_); S_ = mueller(vec4(1, 0, 0, 0), 1. - R.x, 1. - R.y, sqrt((1. - R.x) * (1. - R.y)), 0.); X_ = s; L_ = .5 * (R.x + R.y) * seen(p, reflect(d, N), eye);
    gZone = INNARDS && int(q.fx.x + .5) == FX_ZONES ? zone(p, q.fx.y) : 0.; P_ = p; inside(kt, N, n_, S_, X_, K_, D_); if (ROUNDED) keepSide(pl[(base + first) * 2].xyz, -1., K_, D_); scat = INNARDS ? fog() : 0.; bulk = INNARDS ? 0. : absorb(p, d, 0.); return true;
}
bool gamble() {   // follow faint light, and light caught going round and round, only some of the time, and count it for more when it is
    if (S_.x < 1e-4) return false; if (b_ > 20 && S_.x < 4.) { if (rnd() > .8) return false; S_ /= .8; }
    if (S_.x < .15) { float live = S_.x / .15; if (rnd() > live) return false; S_ /= live; } return true;
}
bool goesOn() {   // to the next facet. false: the ray is done
    if (b_++ > 400) return false; float t; int hit = leaveQuick(P_, D_, t); if (hit < 0) return false; vec3 m; int pk = POCKETS ? pocketHit(P_, D_, K_, t, m) : 0;
    if (INNARDS && scat > 0.) { float x = -log(max(1. - rnd(), 1e-7)) / scat; if (x < t) { S_ = vec4(S_.x * exp(-absorb(P_, D_, x) * x), 0, 0, 0); P_ += D_ * x; float z = 1. - 2. * rnd(), f = 2. * PI * rnd(); D_ = vec3(sqrt(max(1. - z * z, 0.)) * vec2(cos(f), sin(f)), z); K_ = D_ * n_; X_ = perp(D_); if (S_.x < .15) { float live = S_.x / .15; if (rnd() > live) return false; S_ /= live; } return true; } }
    float keep; float e = leg(P_, D_, t, b_ - 1, keep); L_ += S_.x * e; S_ *= keep; P_ += D_ * t; if (POCKETS && pk > 0) { through(pk, m, n_, P_, K_, D_, S_, X_, L_); return gamble(); }
    from_ = hit; m = rounded(hit, P_, K_, 1.); float km = dot(K_, m), nk = SPLITS ? length(K_) : abs(n_); vec3 kt = K_ - m * km; float cin = max(abs(km) / nk, 1e-5); vec3 ko = kt + grooves(hit); float kk = dot(ko, ko); vec3 s = cross(K_, m); float sl = length(s); if (sl > 1e-4) turn(S_, X_, D_, s / sl);
    if (COATS && backed(m)) behind(cin, nk, kt, S_);
    else if (kk < 1.) { float ct = sqrt(1. - kk); vec2 a = amps(cin, ct, nk, 1.), R = COATS ? edge(cin, ct, nk, 1.) : a * a; float outp = S_.x * (1. - .5 * (R.x + R.y)) - S_.y * .5 * (R.x - R.y); if (outp > 1e-5) L_ += outp * seen(P_, keepOut(ko + m * ct, pl[(base + hit) * 2].xyz), eye); S_ = mueller(S_, R.x, R.y, coatOf() == 1 ? sqrt(R.x * R.y) : a.x * a.y, 0.); }
    else S_ = twist(S_, sqrt(max(dot(kt, kt) - 1., 0.)) / nk, cin, 1. / (nk * nk));
    inside(kt, m, n_, S_, X_, K_, D_); if (ROUNDED) keepSide(pl[(base + hit) * 2].xyz, -1., K_, D_); return gamble();
}
vec3 spread(uvec3 h, int i, int N) {   // for the wavelength and the spot in the pixel: a frame's rays share the spectrum evenly between them, and every frame starts it where the ones before left the widest gap
    uint k = pc.start + uint(i); return vec3(fract(float(h.x >> 8u) / 16777216. + (float(i) + float(uint(pc.seed) * 2654435769u >> 8u) / 16777216.) / float(N)), vec2((h.yz + k * uvec2(3242174889u, 2447445414u)) >> 8u) / 16777216.);
}
void main() {
    loadStone(); ivec2 px = ivec2(gl_FragCoord.xy); vec4 sum = vec4(0); bool tab = TABLED && u.tab.x > .5; if (tab && (u.tab.y > .5 && u.tab.y < 1.5 || gl_FragCoord.x < u.tab.z)) { o = sum; mom = vec4(0); return; }
    vec3 mid = normalize(u.camF.xyz + u.camR.xyz * ((2. * gl_FragCoord.x / u.misc.y - 1.) * u.camR.w) + u.camU.xyz * ((1. - 2. * gl_FragCoord.y / u.misc.z) * u.camU.w)); const int stones = max(int(u.tab.w + .5), 1); int near = 0;   // a pair of earrings has two traced stones, and more in some designs: which of them could this pixel see?
    for (int i = 0; i < stones; i++) { vec3 v = u.cam.xyz - vec3(g[i].r0.w, g[i].r1.w, g[i].r2.w); if (length(cross(v, mid)) < g[i].sell.w * g[i].info.w + 3. * u.camU.w / u.misc.z * length(v)) near |= 1 << i; }
    float odd = 0.;   // every other ray of this frame against the rest
    if (near != 0) {
        if (tab) loadLamp(); seed(uint(px.x) * 1973u + uint(px.y) * 9277u); uvec3 h; h.x = rs; rnd(); h.y = rs; rnd(); h.z = rs; seed(uint(px.x) * 1973u + uint(px.y) * 9277u + uint(pc.seed) * 26699u); const int N = max(int(pc.rays), 1); int i = 0; bool live = false, done = false; float pdf = 1.;
        for (;;) {
            if (!live) {
                if (done) { if (isnan(L_) || isinf(L_)) L_ = 0.; vec3 c = cmf(lam) * min(L_, 80.) / (pdf * 106.857); sum += vec4(c, 1.); odd += (i & 1) == 0 ? c.y : -c.y; done = false; } if (i >= N) break; vec3 r = spread(h, i++, N); vec2 f = (vec2(px) + r.yz) / u.misc.yz; vec3 dw = normalize(u.camF.xyz + u.camR.xyz * ((2. * f.x - 1.) * u.camR.w) + u.camU.xyz * ((1. - 2. * f.y) * u.camU.w)); int hit = -1, who = -1, last = -1; float best = 1e9, t0 = 0.;
                for (int k = 0; k < stones; k++) if ((near >> k & 1) == 1) { if (stones > 1) loadStone(k); last = k; float t; int e = enterQuick(toLocal(u.cam.xyz - center()) / q.info.w, toLocal(dw), t); if (e >= 0 && t * q.info.w < best) { best = t * q.info.w; t0 = t; hit = e; who = k; } }
                if (hit < 0) continue; if (who != last) loadStone(who); vec3 d = toLocal(dw); if (tab && blocked(u.cam.xyz, W(d), t0 * q.info.w)) continue;
                pdf = pickLam(r.x); spectra(); live = enters(toLocal(u.cam.xyz - center()) / q.info.w + d * t0, d, hit); done = true;
            }
            for (int k = 0; k < 8 && live; k++) live = goesOn();   // the card traces 32 pixels in step, and starting a ray costs as much as two legs: so not at every leg, where hardly any would need it
        }
        sum /= float(N); odd /= float(N); if (mode == 2) sum.xyz *= vec3(.827, 1., 3.7);   // eyes adapt to candlelight, but only about two thirds of the way
        sum.xyz = toRGB(sum.xyz);
    }
    float y = dot(sum.rgb, vec3(.2126, .7152, .0722)); mom = vec4(y * y, y, odd * odd, 1.); o = sum; if (pc.weight < 1.) { o = mix(texelFetch(prev, px, 0), o, pc.weight); mom = mix(texelFetch(prevMom, px, 0), mom, pc.weight); }
}
