#version 460
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec4 Nn; layout(location = 2) in vec2 uv; layout(location = 3) in vec4 col; layout(location = 4) in vec3 lp; layout(location = 5) flat in int id;
layout(location = 0) out vec4 o;

const vec3 SAP[8] = vec3[](vec3(.90,.80,.62), vec3(.93,.88,.74), vec3(.90,.79,.58), vec3(.93,.80,.56), vec3(.86,.73,.51), vec3(.92,.78,.56), vec3(.93,.85,.68), vec3(.91,.77,.58));
const vec3 HRT[8] = vec3[](vec3(.80,.63,.43), vec3(.86,.78,.60), vec3(.67,.46,.30), vec3(.80,.52,.31), vec3(.63,.46,.29), vec3(.76,.46,.27), vec3(.86,.72,.52), vec3(.58,.25,.16));
const float BT[8] = float[](.045, .05, .06, .07, .07, .085, .03, .085);

// ---- bark. It is worked out on the unrolled trunk: x runs round it, y up it, both in meters, and x closes on itself after W.
// Every species grows its own: papery sheets, plates that lift at the ends, jigsaw scales, corky ridges, long fibers.
float h12(vec2 i, float w, float s) { i.x = mod(i.x, w); vec3 p = fract(vec3(i.xyx) * vec3(.1031, .1030, .0973) + s * .137); p += dot(p, p.yzx + 33.33); return fract((p.x + p.y) * p.z); }
float n2(vec2 p, float w, float s) { vec2 i = floor(p), f = fract(p); f = f * f * (3 - 2 * f); return mix(mix(h12(i, w, s), h12(i + vec2(1, 0), w, s), f.x), mix(h12(i + vec2(0, 1), w, s), h12(i + vec2(1, 1), w, s), f.x), f.y); }
// noise with cells sx by sy meters that fits round the trunk a whole number of times
float nz(vec2 p, float W, float sx, float sy, float s) { float n = max(3, floor(W / sx + 0.5)); return n2(vec2(p.x / W * n, p.y / sy), n, s); }
// plates: x how far to the nearest crack (0 in it), y a number for the plate, zw where in the plate, from its middle
vec4 plates(vec2 p, float W, float sx, float sy, float jit, float s) {
    float n = max(3, floor(W / sx + 0.5)); vec2 q = vec2(p.x / W * n, p.y / sy), i = floor(q), f = q - i, br = vec2(0), bo = vec2(0); float d1 = 9, id = 0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 o = vec2(x, y), c = i + o; vec2 r = o + 0.5 + jit * (vec2(h12(c, n, s), h12(c, n, s + 3)) - 0.5) - f; float d = dot(r, r); if (d < d1) { d1 = d; br = r; bo = o; id = h12(c, n, s + 7); } }
    float e = 9; for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { vec2 o = vec2(x, y), c = i + o; if (o == bo) continue; vec2 r = o + 0.5 + jit * (vec2(h12(c, n, s), h12(c, n, s + 3)) - 0.5) - f; vec2 k = r - br; k = normalize(k); e = min(e, dot(0.5 * (r + br), k) / length(k * vec2(1, sx / sy))); } return vec4(e, id, -br);
}
float ridge(vec2 p, float W, float sx, float sy, float s) { p.x += sx * 0.9 * (nz(p, W, sx * 1.6, sy * 0.45, s + 5) - 0.5); return abs(nz(p, W, sx, sy, s) - 0.5) * 2; }   // 0 in the furrow
// height: 0 at the bottom of a crack, 1 on the outside. t: a second number the color uses
float barkH(vec2 p, float W, int sp, float s, out float t) {
    float fine = nz(p, W, .004, .012, s + 20); t = 0;
    if (sp == 0) { float len = nz(p, W, .05, .011, s), row = nz(p, W, .30, .10, s + 2), dash = smoothstep(.70, .76, len) * smoothstep(.40, .62, row); vec4 c = plates(p, W, .24, .34, .8, s + 4); float eye = c.y > .72 ? smoothstep(.30, .16, length(c.zw * vec2(1, 2.6) + vec2(0, abs(c.z) * .9))) : 0; float curl = nz(p, W, .16, .055, s + 9), lip = smoothstep(.60, .63, curl) * smoothstep(.74, .66, curl); t = max(dash, eye); return 0.72 - 0.45 * t + 0.55 * lip + 0.05 * fine; }
    if (sp == 1) { vec4 c = plates(p, W, .17, .26, .9, s); float eye = c.y > .62 ? smoothstep(.34, .20, length(c.zw * vec2(1, 2.0))) : 0, foot = smoothstep(1.1, .1, p.y + .5 * nz(p, W, .06, .2, s + 3)); float r = smoothstep(.05, .5, ridge(p, W, .035, .16, s + 6)); t = max(eye, foot * (1 - r)); return mix(.8 - .5 * eye + .12 * nz(p, W, .02, .012, s + 8), r, foot); }
    if (sp == 2) { vec4 c = plates(p, W, .055, .42, .85, s); float e = smoothstep(.02, .16, c.x), lift = smoothstep(-.1, .55, abs(c.w)); t = c.y; return e * (.45 + .45 * lift * (.5 + c.y)) + .12 * nz(p, W, .006, .09, s + 5) * e; }
    if (sp == 3) { vec4 c = plates(p + .012 * vec2(nz(p, W, .02, .02, s + 1), nz(p, W, .02, .02, s + 2)), W, .062, .105, .95, s); float e = smoothstep(.015, .13, c.x), fl = nz(p, W, .024, .017, s + 6) + .35 * c.y; t = fract(fl * 3.2); return e * (.55 + .13 * floor(fl * 3.2)) + .05 * fine; }
    if (sp == 4) { vec2 q = p + vec2(.022 * (nz(p, W, .07, .09, s + 1) - .5), .03 * nz(p, W, .03, .05, s + 2)); vec4 c = plates(q, W, .040, .15, .95, s); float k = smoothstep(.0, .30, c.x + .10 * (nz(p, W, .010, .022, s + 3) - .5)); vec4 b = plates(q, W, .030, .042, .9, s + 6); float br = smoothstep(.0, .14, b.x); t = .6 * c.y + .4 * nz(p, W, .05, .11, s + 8); return k * mix(.74, 1, br) * (.74 + .16 * c.y) + .14 * nz(p, W, .006, .030, s + 9) * k; }
    if (sp == 5) { vec2 q = p + vec2(.05 * (nz(p, W, .14, .22, s + 1) - .5), .06 * nz(p, W, .06, .10, s + 2)); vec4 c = plates(q, W, .085, .42, .95, s); float k = smoothstep(.0, .34, c.x + .10 * (nz(p, W, .018, .05, s + 3) - .5)); vec4 b = plates(q, W, .036, .085, .9, s + 6); float br = smoothstep(.0, .16, b.x); t = .6 * c.y + .4 * nz(p, W, .08, .05, s + 8); return k * mix(.72, 1, br) * (.72 + .16 * c.y) + .14 * nz(p, W, .010, .05, s + 9) * k; }
    if (sp == 6) { vec4 c = plates(p, W, .036, .040, .95, s); float e = smoothstep(.02, .20, c.x); t = c.y; return e * (.55 + .38 * c.y - .35 * c.w * (.4 + c.y)) + .06 * fine; }
    float r = ridge(p, W, .17, 2.6, s), k = smoothstep(.02, .5, r), f2 = nz(p + vec2(.03 * nz(p, W, .1, .5, s + 2), 0), W, .013, .55, s + 5), f3 = nz(p, W, .005, .22, s + 6); t = nz(p, W, .20, 1.1, s + 8); return k * .66 + .22 * f2 + .12 * f3;
}
vec3 barkC(vec2 p, float W, int sp, float s, float h, float t, float up) {
    float big = nz(p, W, .30, .5, s + 30), sm = nz(p, W, .012, .02, s + 31); vec3 c;
    if (sp == 0) { c = mix(vec3(.88,.86,.81), vec3(.80,.69,.58), smoothstep(.55, .85, nz(p, W, .25, .07, s + 11)) * .8); c = mix(c, vec3(.93,.80,.66), smoothstep(.95, 1.2, h)); c = mix(c, vec3(.13,.11,.10), smoothstep(.25, .75, t)); c = mix(c, vec3(.19,.16,.14), smoothstep(.55, .0, p.y + .4 * big) * .85); }
    else if (sp == 1) { c = mix(vec3(.62,.65,.50), vec3(.74,.74,.66), big); c = mix(c, vec3(.13,.12,.10), smoothstep(.2, .7, t)); }
    else if (sp == 2) { c = mix(vec3(.13,.11,.10), mix(vec3(.45,.42,.38), vec3(.58,.55,.50), t), smoothstep(.05, .55, h)); }
    else if (sp == 3) { c = mix(vec3(.12,.07,.055), mix(vec3(.47,.29,.20), vec3(.66,.45,.33), t * .7 + .3 * sm), smoothstep(.08, .5, h)); c = mix(c, vec3(.78,.46,.26) * (.75 + .35 * h), smoothstep(6, 14, up) * .7); }
    else if (sp == 4) { c = mix(vec3(.11,.095,.08), mix(vec3(.42,.39,.34), vec3(.56,.54,.49), t), smoothstep(.08, .7, h)); }
    else if (sp == 5) { c = mix(vec3(.20,.10,.055), mix(vec3(.36,.29,.245), vec3(.50,.42,.36), t), smoothstep(.10, .62, h)); }
    else if (sp == 6) { c = mix(vec3(.20,.13,.115), mix(vec3(.42,.35,.34), vec3(.58,.52,.50), t), smoothstep(.08, .6, h)); }
    else { c = mix(vec3(.17,.075,.05), mix(vec3(.50,.26,.165), vec3(.62,.41,.31), t), smoothstep(.12, .85, h)); c = mix(c, vec3(.50,.44,.40), smoothstep(.62, .85, big) * .35 * h); }
    return c * (.88 + .24 * sm);
}
const float DEEP[8] = float[](.0022, .0030, .0100, .0085, .0110, .0240, .0060, .0380);   /* how deep the cracks are, meters */
float ggx(vec3 n, vec3 v, vec3 l, float r) { vec3 h = normalize(v + l); float a = r * r, d = max(dot(n, h), 0), k = d * d * (a * a - 1) + 1; return a * a / (3.14159 * k * k) * 0.25 / max(0.15, dot(l, h)); }

void main() {
    int m = int(col.a * 255 + 0.5); vec3 N = normalize(Nn.xyz), V = normalize(S.cam.xyz - wp), c = col.rgb; float ao = clamp(Nn.w, 0, 1), rough = 0.85, spec = 0.03, bump = 0, bs = 0, wrap = 0; Inst q = I[id]; float dist = length(S.cam.xyz - wp), fade = exp(-dist * 0.05);
    if (m == 1) {
        int sp = int(q.a.x + 0.5); float rel = uv.x, y = lp.y, D = q.b.x, bt = max(BT[sp], 0.018 / max(D, 0.05)); vec3 bc; float edge = 1 - bt + (noise(lp * 40) - 0.5) * bt * 0.35;
        if (rel > edge) {
            float W = 3.14159 * max(D, 0.03), an = atan(lp.z, lp.x) / 6.28318 + 0.5, k = clamp(D / 0.35, 0.40, 1.0), dp = DEEP[sp] * k, t, t2; vec2 p = vec2(an * W, y) / k; float W2 = W / k, sd = q.a.y; vec3 tu = vec3(-sin(6.28318 * (an - 0.5)), 0, cos(6.28318 * (an - 0.5))); /* young bark is finer */
            vec3 Tu = normalize(vec3(dot(q.r0.xyz, tu), dot(q.r1.xyz, tu), dot(q.r2.xyz, tu))), Tv = normalize(vec3(q.r0.y, q.r1.y, q.r2.y)); float vn = max(0.55, dot(V, N)), near = smoothstep(16.0, 5.0, dist), h = barkH(p, W2, sp, sd, t);
            if (near > 0) { p -= vec2(dot(V, Tu), dot(V, Tv)) / vn * (1 - clamp(h, 0, 1)) * dp / k * near; h = barkH(p, W2, sp, sd, t); float ep = max(0.0012, dist * 0.0011) / k, hu = barkH(p + vec2(ep, 0), W2, sp, sd, t2), hv = barkH(p + vec2(0, ep), W2, sp, sd, t2); vec2 g = clamp(vec2(hu - h, hv - h) / ep * dp / k, -1.8, 1.8) * near; N = normalize(N - Tu * g.x - Tv * g.y); }
            c = barkC(p, W2, sp, sd, h, t, y); h = clamp(h, 0, 1); bump = h; bs = 0; ao *= mix(0.38, 1, smoothstep(0.0, 0.7, h)); if (near < 1) c *= mix(0.92, 1, near);
            float moss = smoothstep(0.50, 0.72, noise(lp * vec3(3, 1.2, 3) + q.a.y) + 0.25 * smoothstep(1.6, 0.0, y) + 0.12 * N.z) * (sp == 0 ? 0.25 : 0.65), mf = noise(lp * 160); c = mix(c, mix(vec3(.17,.21,.09), vec3(.36,.42,.18), mf) * (0.6 + 0.4 * h), 0.85 * moss * smoothstep(5.0, 0.3, y)); rough = mix(0.85, 0.95, moss);
            if (sp != 7 && sp != 0) { float li = smoothstep(0.66, 0.70, noise(lp * 13 + sd) * 0.6 + 0.4 * noise(lp * 37)) * smoothstep(0.45, 0.65, noise(lp * 1.7 + 9)); c = mix(c, vec3(.58,.63,.52) * (0.75 + 0.35 * mf), li * 0.75 * (1 - moss)); }
            if (q.a.z > 0.5) { float b = abs(y - 1.72 + 0.012 * sin(atan(lp.z, lp.x) * 3) + (noise(lp * 60) - 0.5) * 0.02) - 0.035; c = mix(c, vec3(.16,.42,.78), smoothstep(0.004, -0.004, b) * (0.65 + 0.35 * h)); }
        } else {
            float r = length(lp.xz), e = smoothstep(0.35, 0.85, abs(dot(N, normalize(vec3(q.r0.y, q.r1.y, q.r2.y))))), an = atan(lp.z, lp.x); float per = max(0.0045, D * 0.017), rr = r + D * 0.012 * noise(vec3(cos(an) * 2, sin(an) * 2, q.a.y)) + D * 0.006 * noise(lp * 9), f = fract(rr / per), late = smoothstep(0.45, 0.95, f) * (1 - smoothstep(0.96, 1.0, f));
            float heart = smoothstep(0.80, 0.74, rel); c = mix(SAP[sp], HRT[sp], heart); float vis = clamp(per / max(1e-5, fwidth(rr)) * 0.35, 0, 1); c *= 1 - 0.30 * late * vis * mix(0.75, 1.0, e);
            float gr = noise(vec3(lp.x * 130, y * 7, lp.z * 130)), g2 = noise(vec3(lp.x * 38, y * 2.5, lp.z * 38)); c *= mix(0.80 + 0.26 * gr + 0.16 * (g2 - 0.5), 0.93 + 0.12 * noise(lp * 150), e); bump = gr * (1 - e) + noise(lp * vec3(30, 12, 30)) * 0.5; bs = 0.0022; rough = 0.72; spec = 0.035;
            c = mix(c, vec3(.78,.80,.50), smoothstep(edge - 0.02, edge, rel) * 0.55);
            if (q.b.w > 0) { float R0 = D * 0.5; vec3 e3 = vec3((lp.x - cos(q.b.z) * R0 * 0.72) / (R0 * q.b.w), (y + 0.2) / 1.75, (lp.z - sin(q.b.z) * R0 * 0.72) / (R0 * q.b.w)); float k = length(e3) + 0.05 * sin(lp.x * 9 + lp.z * 5) + 0.04 * sin(y * 7 + lp.z * 8); float ch = smoothstep(1.075, 1.03, k + 0.03 * noise(lp * 14)); c = mix(c, vec3(.085,.075,.07) * (0.6 + 0.8 * noise(lp * vec3(26, 9, 26))), ch); rough = mix(rough, 0.5, ch); ao *= mix(1, 0.8, ch); }
            wrap = 0.18;
        }
    } else if (m == 2) {
        float tr = uv.x, n1 = fbm(vec3(wp.xz * 0.35, 1)), n2 = noise(vec3(wp.xz * 2.3, 4)), n3 = noise(vec3(wp.xz * vec2(31, 27), 2)), n4 = noise(vec3(wp.xz * vec2(70, 88), 9)); vec3 litter = mix(vec3(.33,.22,.14), vec3(.50,.35,.21), n3 * 0.7 + n4 * 0.5 - 0.1); litter = mix(litter, vec3(.62,.46,.26), smoothstep(0.80, 0.9, n4) * 0.6); vec3 moss = mix(vec3(.19,.25,.08), vec3(.37,.43,.15), n3); c = mix(litter, moss, smoothstep(0.46, 0.60, n1 + (n2 - 0.5) * 0.25) * 0.85);
        if (abs(wp.x) > 118 || wp.z < -58 || wp.z > 508) { float fr = smoothstep(0, 14, max(abs(wp.x) - 118, max(-58 - wp.z, wp.z - 508))); vec3 gr = mix(vec3(.30,.36,.14), vec3(.50,.50,.24), n1 * 0.7 + n4 * 0.4); c = mix(c, gr, fr); } /* open hills beyond the fence */
        vec3 dirt = mix(vec3(.38,.29,.21), vec3(.50,.40,.30), n2 * 0.6 + n4 * 0.4); c = mix(c, dirt, smoothstep(0.35, 0.75, tr + (n2 - 0.5) * 0.4)); c = mix(c, litter * 0.92, smoothstep(0.62, 0.8, n3) * 0.5); bump = n3 * 0.6 + n4 * 0.25 + n2; bs = 0.006; ao *= 0.78 + 0.22 * n3;
    } else if (m == 3) { float br = smoothstep(0.5, 0.7, c.r); float sc = noise(vec3(lp.x * 700, lp.y * 60, lp.z * 40)); rough = mix(0.46, 0.20, br) + 0.12 * sc; spec = mix(0.35, 0.75, br); c *= mix(0.7 + 0.5 * noise(lp * 60), 0.95 + 0.1 * sc, br); if (br < 0.5) c = mix(c, vec3(.30,.18,.12), smoothstep(0.62, 0.8, noise(lp * 45 + 3)) * 0.5); }
    else if (m == 4) { float g = noise(vec3(lp.x * 9, lp.yz * 210)), g2 = noise(vec3(lp.x * 3, lp.yz * 60)); c *= 0.72 + 0.34 * g + 0.22 * g2; c *= mix(1.0, 0.72, smoothstep(0.55, 1.0, noise(vec3(lp.x * 14, lp.yz * 20)))); rough = 0.42; spec = 0.05; }
    else if (m == 5) { vec2 k = vec2(uv.x * 5 / 6.28318 * 2, uv.y * 9); vec2 f = fract(k); float a = step(f.x, 0.5), b = step(f.y, 0.5); vec3 red = vec3(.50,.13,.11), dk = vec3(.09,.07,.08); c = mix(red, dk, (a + b) * 0.42); vec2 ln = abs(fract(k * 1.0 + 0.25) - 0.5); c = mix(c, vec3(.80,.68,.44), max(step(ln.x, 0.022), step(ln.y, 0.022)) * 0.55); float w = sin(uv.x * 160) * sin(uv.y * 330); c *= 0.88 + 0.12 * w; bump = noise(vec3(uv * vec2(3, 5), 2)); bs = 0.02; rough = 0.95; }
    else if (m == 6) { float g = noise(lp * 260), w = noise(lp * 40); c *= 0.70 + 0.30 * g + 0.22 * w; bump = g * 0.4 + w; bs = 0.0016; rough = 0.62; spec = 0.045; }
    else if (m == 7) { float n = fbm(lp * 2.6 + q.a.y); c = mix(vec3(.30,.30,.29), vec3(.52,.51,.47), n); c = mix(c, vec3(.27,.34,.12), smoothstep(0.25, 0.75, N.y + (n - 0.5) * 1.3)); bump = n + noise(lp * 22) * 0.2; bs = 0.05; }
    else if (m == 8) { int sp = int(q.a.x + 0.5); c = mix(SAP[sp], HRT[sp], q.a.y); c *= 0.80 + 0.25 * noise(vec3(lp.x * 60, lp.y * 5, lp.z * 60) + wp * 0); rough = 0.8; if (q.a.z > 0.5 && N.y != 0 && uv.x + uv.y < 0.6) c *= 0.55; wrap = 0.2; }
    else if (m == 9) { c *= 0.85 + 0.2 * noise(lp * 40); }
    if (bs > 0) { vec3 dx = dFdx(wp), dy = dFdy(wp); float hx = dFdx(bump), hy = dFdy(bump); vec3 r1 = cross(dy, N), r2 = cross(N, dx); float det = dot(dx, r1); vec3 g = sign(det) * (hx * r1 + hy * r2) / max(abs(det), 1e-12) * bs * fade * clamp(0.014 / (length(dx) + length(dy)), 0, 1); g *= min(1, (m == 2 ? 0.35 : 1.1) / max(length(g), 1e-6)); N = normalize(N - g); }
    c *= c; float nl = dot(N, S.sunD.xyz), dl = clamp((nl + wrap) / (1 + wrap), 0, 1), sh = dl > 0 ? shadowAt(wp, normalize(Nn.xyz)) : 0; vec3 L = c * (ambient(N) * ao + S.sunC.rgb * (dl * sh));
    float F = spec + (1 - spec) * pow(clamp(1 - dot(N, V), 0, 1), 5) * (1 - rough) * 0.7; vec3 R = reflect(-V, N); vec3 env = mix(S.gndC.rgb * 0.6, S.skyC.rgb * 1.6, smoothstep(-0.2, 0.7, R.y + 0.25 * (noise(R * 4) - 0.5))); L += env * F * ao * (m == 3 ? 1.0 : 0.35) * (m == 3 ? mix(vec3(1), c, 0.5) : vec3(1)); L += S.sunC.rgb * sh * max(nl, 0) * spec * ggx(N, V, S.sunD.xyz, rough); if (m == 3) L -= c * ambient(N) * ao * 0.6;
    o = vec4(max(L, vec3(0)), 1);
}
