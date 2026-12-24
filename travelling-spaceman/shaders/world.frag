#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 0, binding = 3) uniform sampler2DShadow shadowMap;
layout(location = 0) in vec3 wp;
layout(location = 1) in vec3 wn;
layout(location = 2) in vec3 lp;
layout(location = 3) in vec3 ln;
layout(location = 4) in vec2 dt;
layout(location = 5) flat in int id;
layout(location = 0) out vec4 o;
const int K_TERRAIN = 0, K_PLAIN = 1, K_GLOW = 2, K_GLASS = 3, K_DOOR = 4, K_PANEL = 5, K_PAD = 6, K_LIGHT = 7, K_CARPET = 8, K_VISOR = 9, K_MIRROR = 10, K_BEAM = 11, K_MAT = 12, K_CRATE = 13, K_FIG = 14, K_RING = 15, K_ROOF = 16, K_WALL = 17;
float shadow(vec3 p, vec3 n) { vec4 q = g.sh * vec4(p + n * 0.05, 1.0); if (any(greaterThan(abs(q.xy), vec2(0.98)))) return 1.0; vec2 u = q.xy * 0.5 + 0.5; float s = 0.0, px = 1.0 / 2048.0; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) s += textureLod(shadowMap, vec3(u + vec2(x, y) * px * 1.1, q.z + 0.0012), 0.0); return s / 9.0; }
float fil(float d) { float a = fwidth(d) * 0.75 + 1e-4; return 1.0 - smoothstep(-a, a, d); }
float box2(vec2 p, vec2 b, float r) { vec2 d = abs(p) - b + r; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - r; }
void main() {
    Inst I = inst[id]; float keep = floor((I.misc.x + 0.001) / 32.0); I.misc.x -= keep * 32.0; float low = keep > 0.5 ? -0.30 : 0.72; keep = keep > 0.5 ? (9.0 - keep) / 8.0 : 1.0; /* houses (1 to 9) are cut down to a low wall, but only while they hide him; keep: 0 for one that doesn't */ int kd = int(I.misc.x + 0.001); float fo = clamp((I.misc.x - float(kd)) / 0.9, 0.0, 1.0); /* fo: 0 on the island you are on, 1 on all the others */ float time = g.cam.w; vec3 n = normalize(wn), v = normalize(g.cam.xyz - wp); if (!gl_FrontFacing && dot(n, v) < 0.0 && kd != K_TERRAIN) n = -n; bool map = g.rx.w > 0.5;
    // other islands never get in the way: nothing of them is drawn nearer than the spaceman, and they are never seen from inside
    if (fo > 0.01) { if (kd == K_TERRAIN && !gl_FrontFacing && fo > 0.5) discard; float z = dot(g.cam.xyz - wp, g.rz.xyz) / max(g.fix_.x, 0.1); if (z < mix(0.0, mix(0.84, 0.90, h12(floor(gl_FragCoord.xy))), fo)) discard; }
    // whatever stands between the camera and the spaceman is cut open
    if (g.man.w > 0.0 && kd != K_FIG && kd != K_VISOR && kd != K_BEAM) { vec3 ab = g.cam.xyz - g.man.xyz; float t = dot(wp - g.man.xyz, ab) / dot(ab, ab), hi = dot(wp - g.man.xyz, g.up.xyz); if (t > 0.02 && hi > low) { float d = length(wp - g.man.xyz - ab * t), r = mix(1.7, 3.6, min(t * 1.6, 1.0)) * g.man.w * keep; float th = h12(floor(gl_FragCoord.xy)); if (d < r - 0.22 * th) discard; } }
    vec3 alb = I.tint.rgb, glow = vec3(0.0); float gloss = I.tint.a, ao = 1.0, alpha = 1.0; vec3 l = g.sun.xyz; vec3 a = abs(ln); vec2 f; // f: 0..1 across one cell's face
    vec3 cellp = lp + 0.5; if (a.y > a.x && a.y > a.z) f = cellp.xz; else if (a.x > a.z) f = cellp.zy; else f = cellp.xy;
    if (kd == K_TERRAIN) {
        ao = dt.x; int m = int(dt.y + 0.5); vec3 c = floor(lp - ln * 0.25 + 0.5); vec2 u = fract(f) - 0.5; float ck = mod(c.x + c.y + c.z, 2.0); gloss = 0.0;
        if (!gl_FrontFacing) { float hs = fil(abs(fract((lp.x + lp.y + lp.z) * 1.5) - 0.5) - 0.13); o = vec4(I.tint.rgb * (0.30 + 0.09 * hs + 0.10 * a.y + 0.05 * a.x) + g.sa.rgb * 0.3, 1.0); return; } // inside of a cut rock: hatched, like a section on a drawing
        if (m == 1) { // rock: warm, chalky, dotted with little craters. This is the stuff that holds you
            float nz = fbm(lp * 2.3 + 5.0), fine = vn(lp * 21.0); alb = mix(I.tint.rgb, I.misc.yzw, smoothstep(0.42, 0.72, nz) * 0.55); alb *= 0.93 + 0.10 * ck + 0.10 * (fine - 0.5);
            vec3 h = h33(c * 1.7 + floor(ln * 1.5) * 9.0); for (int i = 0; i < 2; i++) { vec2 cc = (vec2(h.x, h.y) - 0.5) * 0.55; float r = 0.06 + 0.13 * h.z * h.z, d = length(u - cc); if (h.z > 0.25) { float in_ = fil(d - r); vec2 s = (u - cc) / r; alb *= 1.0 - in_ * 0.20; alb *= 1.0 + 0.16 * fil(abs(d - r) - 0.012); alb *= 1.0 + in_ * 0.14 * dot(s, vec2(0.6, 0.6)); } h = h33(h * 91.0 + 3.0); }
            alb *= 1.0 - 0.10 * fil(0.485 - max(abs(u.x), abs(u.y)));
        } else if (m == 2) { // bare metal: cold, clean, polished. Nothing holds you here
            alb = mix(vec3(0.70, 0.80, 0.86), vec3(0.80, 0.88, 0.92), ck); float sq = max(abs(u.x), abs(u.y)); alb *= 1.0 - 0.45 * fil(0.482 - sq); vec2 rv = abs(u) - 0.39; float rd = length(rv); alb *= 1.0 - 0.35 * fil(abs(rd - 0.030) - 0.008); alb += 0.10 * fil(rd - 0.022); float st = fract((u.x + u.y) * 0.7 + 0.25); alb += 0.10 * fil(abs(st - 0.30) - 0.05) + 0.07 * fil(abs(st - 0.42) - 0.018); gloss = 0.55;
        } else { alb = vec3(0.17, 0.18, 0.24) * (0.9 + 0.2 * vn(lp * 30.0)); float sq = max(abs(u.x), abs(u.y)); alb *= 1.0 + 0.8 * fil(abs(sq - 0.42) - 0.012); gloss = 0.25; }
    } else if (kd == K_CRATE) { // cargo: a travelling salesman's sample case, brass corners and a strap
        vec2 u = f - 0.5; float e = max(abs(u.x), abs(u.y)), co = max(0.27 - abs(u.x), 0.27 - abs(u.y)); alb = I.tint.rgb * (0.90 + 0.16 * vn(lp * vec3(9.0, 40.0, 9.0))); float strap = fil(abs(abs(u.x) - 0.17) - 0.05); alb = mix(alb, I.misc.yzw, strap); alb = mix(alb, alb * 0.6, fil(abs(e - 0.40) - 0.008)); float br = fil(co) ; alb = mix(alb, vec3(0.95, 0.70, 0.28), br); gloss = mix(0.12, 0.5, br);
        vec2 b = abs(u) - 0.34; alb = mix(alb, vec3(0.5, 0.32, 0.10), fil(length(b) - 0.035)); float lab = box2(u, vec2(0.10, 0.075), 0.02); alb = mix(alb, vec3(0.97, 0.93, 0.80), fil(lab)); alb = mix(alb, vec3(0.80, 0.22, 0.16), fil(abs(u.y) - 0.012) * fil(abs(u.x) - 0.07));
    } else if (kd == K_PANEL) { // gravity panel. y: how much it pulls, z: channel number shown as pips
        vec2 u = f - 0.5; float e = max(abs(u.x), abs(u.y)), A = I.misc.y; vec3 off = vec3(0.72, 0.80, 0.86), on = vec3(0.13, 0.12, 0.20); alb = mix(off, on, A); float z = fract(e * 3.2 + time * 0.55 * step(0.5, A)), ar = fil(abs(z - 0.5) - 0.13) * fil(e - 0.43) * fil(0.05 - e); vec3 hot = I.tint.rgb; alb = mix(alb, hot * mix(0.55, 1.0, A), ar * mix(0.40, 1.0, A)); glow = hot * ar * A * 1.1; float fr = fil(0.455 - e); alb = mix(alb, hot * 0.7, fr); glow += hot * fr * (0.10 + 0.5 * A); gloss = mix(0.55, 0.12, A);
    } else if (kd == K_PAD) { // plate that wants something heavy. y: held down
        vec2 u = lp.xz; float e = box2(u, vec2(0.42), 0.10), A = I.misc.y; vec3 hot = I.tint.rgb; alb = mix(vec3(0.16, 0.16, 0.22), hot, fil(abs(e + 0.045) - 0.03)); float x = min(abs(u.x), abs(u.y)); float pl = fil(x - 0.04) * fil(max(abs(u.x), abs(u.y)) - 0.20); alb = mix(alb, hot, pl); glow = hot * (fil(abs(e + 0.045) - 0.03) + pl) * mix(0.35 + 0.15 * sin(time * 3.0), 1.5, A); gloss = 0.3;
    } else if (kd == K_LIGHT) { // hard light. y: how solid
        vec2 u = f - 0.5; float e = max(abs(u.x), abs(u.y)), A = I.misc.y; vec3 hot = I.tint.rgb; float ln2 = fil(abs(fract((u.x + u.y) * 3.0 + time * 0.35) - 0.5) - 0.09); float fr = fil(0.462 - e); float dash = step(0.5, fract((u.x + u.y) * 5.0)); alpha = mix(fr * dash * 0.55, 0.62 + 0.38 * fr, A); alb = hot * 0.5; glow = hot * mix(0.35, 0.42 + 1.1 * fr + 0.35 * ln2, A); gloss = 0.3 * A;
    } else if (kd == K_DOOR) { // force field. y: how shut
        vec2 u = f - 0.5; float e = max(abs(u.x), abs(u.y)), A = I.misc.y; vec3 hot = I.tint.rgb; vec2 q = u * 5.0; float wv = fil(abs(fract(q.y + 0.25 * sin(q.x * 3.0 + time * 4.0) - time * 0.6) - 0.5) - 0.12); float fr = fil(0.455 - e), dash = step(0.5, fract((u.x - u.y) * 5.0)); alpha = mix(fr * dash * 0.45, 0.42 + 0.4 * wv + fr, A); alb = hot * 0.3; glow = hot * mix(0.3, 0.35 + 0.8 * wv + 1.3 * fr, A);
    } else if (kd == K_CARPET) { // the red carpet your customers roll out
        vec2 u = lp.xz; float e = abs(u.x); alb = mix(I.tint.rgb, I.misc.yzw, fil(abs(e - 0.36) - 0.025)); alb *= 0.88 + 0.24 * vn(lp * vec3(60.0, 1.0, 60.0)); float dm = abs(u.x) + abs(fract(u.y + 0.5) - 0.5); alb = mix(alb, I.misc.yzw, fil(abs(dm - 0.15) - 0.018) * 0.85);
    } else if (kd == K_MAT) { vec2 u = lp.xz; alb = mix(I.tint.rgb, I.misc.yzw, fil(abs(box2(u, vec2(0.36, 0.25), 0.05)) - 0.018)); float t = abs(u.x) * 0.9 + abs(u.y) * 1.4; float s = max(abs(u.x) * 3.0 + abs(u.y) * 0.75, 0.0), s2 = abs(u.x) * 0.75 + abs(u.y) * 3.0; alb = mix(alb, I.misc.yzw, fil(min(s, s2) - 0.16)); alb *= 0.84 + 0.32 * vn(lp * vec3(70.0, 1.0, 70.0)); }
    else if (kd == K_ROOF || kd == K_WALL) { // houses. Measured in cells, not in parts, so boards and tiles are the same size everywhere
        vec3 sz = vec3(length(vec3(I.w[0].x, I.w[1].x, I.w[2].x)), length(vec3(I.w[0].y, I.w[1].y, I.w[2].y)), length(vec3(I.w[0].z, I.w[1].z, I.w[2].z))), q = lp * sz; int st = int(I.misc.y + 0.5);
        if (kd == K_ROOF) { // rounded tiles in staggered rows. y: 0 for a slab whose x goes downhill, 1 for a roof that stands up
            float r = (st == 0 ? q.x : -q.y) * 8.0 + 20.0, s = (st == 0 || a.x > a.z ? q.z : q.x) * 7.0; if (st == 0 ? a.y > 0.5 : a.y < 0.8) { float row = floor(r), v = fract(r), w = s + 0.5 * mod(row, 2.0) + 40.0, k = fract(w) * 2.0 - 1.0, e = v - (0.62 + 0.36 * (1.0 - k * k)); vec2 id2 = vec2(floor(w), row); if (e > 0.0) id2 = vec2(floor(w + 0.5) + 0.5, row + 1.0); alb *= 0.86 + 0.26 * h12(id2 + 3.0); alb *= 1.0 - 0.38 * (1.0 - smoothstep(0.0, 0.20, abs(e))) * step(0.0, e) - 0.22 * fil(abs(e) - 0.02); } gloss = 0.12;
        } else { // y: 0 plaster, 1 boards, 2 bricks, 3 riveted plates
            float h = q.y + sz.y * 0.5 * step(-0.001, 0.5 - abs(lp.y)), t = a.x > a.z ? q.z : q.x; bool side = a.y < 0.5; alb *= 0.95 + 0.10 * vn(q * 14.0);
            if (side && st == 1) { float b = fract(h * 7.0 + 0.02); alb *= 0.94 + 0.10 * b; alb *= 1.0 - 0.32 * fil(b - 0.07); } else if (side && st == 2) { float r = h * 10.0, row = floor(r), w = t * 5.0 + 0.5 * mod(row, 2.0) + 20.0; vec2 m = abs(vec2(fract(w), fract(r)) - 0.5); float mo = max(fil(0.455 - m.x), fil(0.40 - m.y)); alb *= 0.82 + 0.34 * h12(vec2(floor(w), row) + 7.0); alb = mix(alb, vec3(0.80, 0.74, 0.66), mo * 0.7); } else if (side && st == 3) { float b = fract(h * 2.6); alb *= 1.0 - 0.35 * fil(b - 0.035); gloss = 0.35; }
            ao *= mix(0.62, 1.0, smoothstep(-0.02, 0.30, h));
        } }
    else if (kd == K_RING) { float r = length(lp.xz); alb = I.tint.rgb; glow = alb * I.misc.y; }
    vec3 N = n; float nl = max(dot(N, l), 0.0), sh = nl > 0.0 && !map ? shadow(wp, N) : 1.0; vec3 r = reflect(-v, N); float fr = pow(1.0 - max(dot(N, v), 0.0), 4.0);
    if (kd == K_BEAM) { float e = 1.0 - abs(dot(normalize(wn), v)); float core = pow(1.0 - e, 2.0); o = vec4(mix(I.tint.rgb, vec3(1.0), 0.45 * core) * I.misc.y * (0.92 + 0.08 * sin(time * 40.0)), I.tint.a * mix(0.25, 1.0, core) * (1.0 - 0.75 * fo)); return; }
    if (kd == K_GLOW || kd == K_FIG || kd == K_PLAIN) glow += alb * I.misc.y;
    float hemi = dot(N, g.up.xyz) * 0.5 + 0.5; vec3 amb = mix(vec3(0.26, 0.20, 0.36), vec3(0.50, 0.56, 0.70), hemi) + skySoft(N) * 0.5; vec3 col = alb * (amb * ao + vec3(1.28, 1.14, 0.90) * nl * sh);
    if (kd == K_VISOR) { vec3 s = skySoft(r) * 1.2 + vec3(0.05, 0.10, 0.16); float hz = smoothstep(-0.12, 0.02, dot(r, g.up.xyz)); s = mix(vec3(0.42, 0.22, 0.14), s, hz); s += vec3(1.0, 0.85, 0.6) * smoothstep(0.90, 0.97, dot(r, l)) * 2.0; col = mix(I.tint.rgb * 0.25, s, 0.55 + 0.45 * fr); }
    else if (kd == K_MIRROR) { vec3 s = skySoft(r) * 1.5 + vec3(0.30, 0.36, 0.42); float b = fract(dot(lp.xy, vec2(0.9, 0.7)) * 1.4 + 0.1); s += 0.35 * fil(abs(b - 0.3) - 0.07) + 0.25 * fil(abs(b - 0.47) - 0.02); alpha = I.tint.a; col = s * I.tint.rgb + I.tint.rgb * 0.08; }
    else if (gloss > 0.0) { col = mix(col, skySoft(r) * 1.3 + vec3(0.12, 0.14, 0.18), clamp(gloss * (0.22 + 0.78 * fr), 0.0, 1.0)); col += gloss * pow(max(dot(r, l), 0.0), 50.0) * 1.2 * sh; }
    col += glow + g.sc.rgb * fr * 0.22 * (kd == K_TERRAIN ? ao : 1.0); if (kd == K_GLASS) alpha = I.tint.a + fr * 0.5;
    float d = length(g.cam.xyz - wp), fog = map ? 0.0 : (1.0 - exp(-max(d - 22.0, 0.0) * 0.012)) * g.sa.w; fog = max(fog, fo * mix(0.52, 0.86, smoothstep(5.0, 30.0, length(wp - g.man.xyz)))); col = mix(col, skySoft(-v) * 1.15, fog); o = vec4(col, alpha);
}
