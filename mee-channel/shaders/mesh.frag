#version 460
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec4 Nn; layout(location = 2) in vec2 uv; layout(location = 3) in vec4 col; layout(location = 4) in vec3 lp; layout(location = 5) flat in int id;
layout(location = 0) out vec4 o;

const vec3 SAP[8] = vec3[](vec3(.90,.80,.62), vec3(.93,.88,.74), vec3(.90,.79,.58), vec3(.93,.80,.56), vec3(.86,.73,.51), vec3(.92,.78,.56), vec3(.93,.85,.68), vec3(.91,.77,.58));
const vec3 HRT[8] = vec3[](vec3(.80,.63,.43), vec3(.86,.78,.60), vec3(.67,.46,.30), vec3(.80,.52,.31), vec3(.63,.46,.29), vec3(.76,.46,.27), vec3(.86,.72,.52), vec3(.58,.25,.16));
const float BT[8] = float[](.045, .05, .06, .07, .07, .085, .03, .085);

float furrow(vec3 p, float f, float st) { vec3 q = vec3(p.x * f, p.y * f / st, p.z * f); q.xz += 0.7 * (noise(q * 0.6 + 5) - 0.5); float n = abs(noise(q) - 0.5) * 2, m = abs(noise(q * 2.1 + 11) - 0.5) * 2; return smoothstep(0.02, 0.55, n) * 0.75 + 0.25 * smoothstep(0.0, 0.6, m); }
// bark height (0 crevice .. 1 plate) and color
float bark(vec3 p, int sp, float seed, out vec3 c) {
    vec3 q = p + seed * 1.37; float h, fine = noise(q * vec3(90, 40, 90));
    if (sp == 0) { float m = noise(vec3(q.x * 7, q.y * 75, q.z * 7)), b = noise(q * vec3(5, 9, 5)); float d = smoothstep(0.70, 0.78, m) * smoothstep(0.35, 0.6, b); c = mix(vec3(.86,.84,.79), vec3(.80,.70,.60), smoothstep(0.55, 0.8, noise(q * vec3(4, 22, 4)))); c = mix(c, vec3(.17,.14,.13), d); h = 1 - 0.5 * d; c = mix(c, vec3(.20,.17,.15), smoothstep(0.35, 0.0, p.y) * 0.8 * furrow(q, 25, 4)); }
    else if (sp == 1) { float d = smoothstep(0.74, 0.80, noise(q * vec3(8, 14, 8))); c = mix(vec3(.63,.65,.52), vec3(.70,.70,.62), noise(q * vec3(3, 8, 3))); c = mix(c, vec3(.16,.15,.13), d); h = 1 - 0.4 * d; h = mix(h, furrow(q, 24, 5), smoothstep(0.9, 0.1, p.y)); c *= mix(0.55, 1, h); }
    else if (sp == 2) { h = furrow(q, 24, 9); c = mix(vec3(.20,.18,.16), vec3(.52,.49,.44), h); }
    else if (sp == 3) { h = furrow(q, 12, 2.3); c = mix(vec3(.17,.11,.09), mix(vec3(.52,.33,.23), vec3(.62,.42,.30), noise(q * 9)), h); c = mix(c, vec3(.74,.45,.26), smoothstep(6, 14, p.y) * 0.7); }
    else if (sp == 4) { h = furrow(q, 20, 4.5); c = mix(vec3(.17,.15,.13), vec3(.50,.47,.41), h); }
    else if (sp == 5) { h = furrow(q, 9.5, 5.5); c = mix(vec3(.15,.10,.08), mix(vec3(.40,.33,.28), vec3(.47,.36,.27), noise(q * 5)), h); }
    else if (sp == 6) { h = furrow(q, 13, 1.1); c = mix(vec3(.20,.16,.15), vec3(.49,.43,.41), h); }
    else { h = furrow(q, 3.6, 15) * 0.75 + 0.25 * furrow(q + 3, 17, 18); c = mix(vec3(.17,.08,.06), mix(vec3(.52,.29,.19), vec3(.60,.40,.30), noise(q * vec3(2, .5, 2))), h); }
    return h * 0.9 + 0.1 * fine;
}
float ggx(vec3 n, vec3 v, vec3 l, float r) { vec3 h = normalize(v + l); float a = r * r, d = max(dot(n, h), 0), k = d * d * (a * a - 1) + 1; return a * a / (3.14159 * k * k) * 0.25 / max(0.15, dot(l, h)); }

void main() {
    int m = int(col.a * 255 + 0.5); vec3 N = normalize(Nn.xyz), V = normalize(S.cam.xyz - wp), c = col.rgb; float ao = clamp(Nn.w, 0, 1), rough = 0.85, spec = 0.03, bump = 0, bs = 0, wrap = 0; Inst q = I[id]; float dist = length(S.cam.xyz - wp), fade = exp(-dist * 0.05);
    if (m == 1) {
        int sp = int(q.a.x + 0.5); float rel = uv.x, y = lp.y, D = q.b.x, bt = BT[sp]; vec3 bc; float edge = 1 - bt + (noise(lp * 40) - 0.5) * bt * 0.35;
        if (rel > edge) {
            float h = bark(lp, sp, q.a.y, bc); c = bc; bump = h; bs = sp == 7 ? 0.050 : sp == 0 || sp == 1 ? 0.004 : 0.014; ao *= mix(0.45, 1, h);
            float moss = smoothstep(0.50, 0.72, noise(lp * vec3(3, 1.2, 3) + q.a.y) + 0.25 * smoothstep(1.6, 0.0, y) + 0.12 * N.z) * (sp == 0 ? 0.25 : 0.65); c = mix(c, vec3(.27,.31,.17) * (0.55 + 0.45 * h) * (0.8 + 0.4 * noise(lp * 55)), 0.8 * moss * smoothstep(5.0, 0.3, y));
            if (q.a.z > 0.5) { float b = abs(y - 1.72 + 0.012 * sin(atan(lp.z, lp.x) * 3) + (noise(lp * 60) - 0.5) * 0.02) - 0.035; c = mix(c, vec3(.16,.42,.78), smoothstep(0.004, -0.004, b) * (0.65 + 0.35 * h)); }
        } else {
            float r = length(lp.xz), e = smoothstep(0.35, 0.85, abs(N.y)), an = atan(lp.z, lp.x); float per = max(0.0045, D * 0.017), rr = r + D * 0.012 * noise(vec3(cos(an) * 2, sin(an) * 2, q.a.y)) + D * 0.006 * noise(lp * 9), f = fract(rr / per), late = smoothstep(0.45, 0.95, f) * (1 - smoothstep(0.96, 1.0, f));
            float heart = smoothstep(0.80, 0.74, rel); c = mix(SAP[sp], HRT[sp], heart); float vis = clamp(per / max(1e-5, fwidth(rr)) * 0.35, 0, 1); c *= 1 - 0.30 * late * vis * mix(0.75, 1.0, e);
            float gr = noise(vec3(lp.x * 130, y * 7, lp.z * 130)), g2 = noise(vec3(lp.x * 38, y * 2.5, lp.z * 38)); c *= mix(0.80 + 0.26 * gr + 0.16 * (g2 - 0.5), 0.93 + 0.12 * noise(lp * 150), e); bump = gr * (1 - e) + noise(lp * vec3(30, 12, 30)) * 0.5; bs = 0.0022; rough = 0.72; spec = 0.035;
            c = mix(c, vec3(.78,.80,.50), smoothstep(edge - 0.02, edge, rel) * 0.55);
            if (q.b.w > 0) { float R0 = D * 0.5; vec3 e3 = vec3((lp.x - cos(q.b.z) * R0 * 0.72) / (R0 * q.b.w), (y + 0.2) / 1.75, (lp.z - sin(q.b.z) * R0 * 0.72) / (R0 * q.b.w)); float k = length(e3) + 0.05 * sin(lp.x * 9 + lp.z * 5) + 0.04 * sin(y * 7 + lp.z * 8); float ch = smoothstep(1.075, 1.03, k + 0.03 * noise(lp * 14)); c = mix(c, vec3(.085,.075,.07) * (0.6 + 0.8 * noise(lp * vec3(26, 9, 26))), ch); rough = mix(rough, 0.5, ch); ao *= mix(1, 0.8, ch); }
            wrap = 0.18;
        }
    } else if (m == 2) {
        float tr = uv.x, n1 = fbm(vec3(wp.xz * 0.35, 1)), n2 = noise(vec3(wp.xz * 2.3, 4)), n3 = noise(vec3(wp.xz * vec2(31, 27), 2)), n4 = noise(vec3(wp.xz * vec2(70, 88), 9)); vec3 litter = mix(vec3(.33,.22,.14), vec3(.50,.35,.21), n3 * 0.7 + n4 * 0.5 - 0.1); litter = mix(litter, vec3(.62,.46,.26), smoothstep(0.80, 0.9, n4) * 0.6); vec3 moss = mix(vec3(.19,.25,.08), vec3(.37,.43,.15), n3); c = mix(litter, moss, smoothstep(0.46, 0.60, n1 + (n2 - 0.5) * 0.25) * 0.85);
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
