#version 450
// Black, unless something lights it. Lights: muzzle flashes (one frame each) and the lamps that come on between rounds.
// Sonar: a thin ring of cold light that runs outward from where you pinged. Neither passes through walls: every wall
// in the arena is a full-height grid cell, so a 2D walk across the grid toward the light is an exact shadow test.
layout(set = 0, binding = 0) uniform U { mat4 vp; vec4 cam; vec4 amb; vec4 lp[6]; vec4 lc[6]; vec4 pg[4]; vec4 pc[4]; vec4 info; uvec4 grid[8]; } u;
layout(push_constant) uniform P { vec4 xf; vec4 tint; } pc;
layout(location = 0) in vec3 wp;
layout(location = 1) in vec3 wn;
layout(location = 2) in vec3 col;
layout(location = 3) flat in float mat;
layout(location = 0) out vec4 o;

bool wallc(ivec2 c) {
    int N = int(u.info.z); if (c.x < 0 || c.y < 0 || c.x >= N || c.y >= N) return true;
    int i = c.y * N + c.x; uint w = u.grid[i >> 7][(i >> 5) & 3]; return ((w >> uint(i & 31)) & 1u) != 0u;
}
float vis(vec2 a, vec2 b) {
    float cs = u.info.w; vec2 p = a / cs, q = b / cs, d = q - p; ivec2 c = ivec2(floor(p));
    if (wallc(c)) return 0.0;
    ivec2 st = ivec2(sign(d)); vec2 td = vec2(d.x != 0.0 ? 1.0 / abs(d.x) : 1e30, d.y != 0.0 ? 1.0 / abs(d.y) : 1e30);
    vec2 tm = vec2(st.x > 0 ? (float(c.x) + 1.0 - p.x) * td.x : (st.x < 0 ? (p.x - float(c.x)) * td.x : 1e30),
                   st.y > 0 ? (float(c.y) + 1.0 - p.y) * td.y : (st.y < 0 ? (p.y - float(c.y)) * td.y : 1e30));
    for (int i = 0; i < 80; i++) {
        float t; if (tm.x < tm.y) { t = tm.x; c.x += st.x; tm.x += td.x; } else { t = tm.y; c.y += st.y; tm.y += td.y; }
        if (t >= 1.0) return 1.0; if (wallc(c)) return 0.0;
    }
    return 1.0;
}
float h(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h(i), h(i + vec2(1, 0)), f.x), mix(h(i + vec2(0, 1)), h(i + vec2(1, 1)), f.x), f.y); }

void main() {
    int m = int(mat + 0.5);
    if (m == 8) { o = vec4(col * pc.tint.a, 1.0); return; }   // the flash itself
    vec3 n = normalize(wn), base = col; float spec = 0.08, rough = 16.0;
    if (m == 0) {   // concrete: stains, slab joints
        float s = noise(wp.xz * 1.3) * 0.5 + noise(wp.xz * 6.0) * 0.25; base *= 0.7 + 0.45 * s; vec2 g = abs(fract(wp.xz / 2.0) - 0.5); if (min(g.x, g.y) < 0.012) base *= 0.55;
    } else if (m == 1) {   // grating: a lattice of holes over a void
        vec2 g = fract(wp.xz * 5.0); float hole = step(0.2, g.x) * step(0.2, g.y); base *= mix(1.1, 0.08, hole); spec = 0.7; rough = 40.0;
    } else if (m == 2) {   // standing water: near black, rings, a hard shine
        vec2 cc = wp.xz - floor(wp.xz / 2.0) * 2.0 - 1.0; float r = sin(length(cc) * 16.0 - u.cam.w * 2.5);
        n = normalize(n + vec3(0.05 * r * cc.x, 0.0, 0.05 * r * cc.y) + vec3(noise(wp.xz * 3.0 + u.cam.w * 0.3) - 0.5, 0.0, noise(wp.zx * 3.0 - u.cam.w * 0.3) - 0.5) * 0.08);
        spec = 1.6; rough = 70.0; base *= 0.8 + 0.3 * noise(wp.xz * 2.0);
    } else if (m == 3) {   // broken glass on concrete
        float s = h(floor(wp.xz * 13.0)); base *= 0.65 + 0.35 * noise(wp.xz * 4.0); if (s > 0.8) { spec = 3.0; rough = 120.0; base *= 1.5; }
    } else if (m == 4 || m == 9) {   // poured concrete walls: panel seams, tie holes, a dark band where water stood
        float along = abs(n.x) > 0.5 ? wp.z : wp.x; vec2 q = vec2(along, wp.y); vec2 pf = fract(q / vec2(1.2, 0.8));
        float seam = (pf.x < 0.02 || pf.y < 0.025) ? 0.6 : 1.0; vec2 th = fract(q / vec2(0.6, 0.4)) - 0.5; float tie = length(th) < 0.035 ? 0.35 : 1.0;
        base *= (0.72 + 0.4 * noise(q * 2.0)) * seam * tie; if (wp.y < 0.3) base *= 0.5;
        if (m == 9) { float sh = fract(wp.y / 0.8); base = sh < 0.08 ? vec3(0.34, 0.26, 0.17) : vec3(0.24, 0.21, 0.18) * (0.5 + 0.9 * h(floor(vec2(along * 2.5, wp.y / 0.8)))); }
    } else if (m == 5) { base *= 0.6 + 0.4 * noise(wp.xz * 0.7); }
    vec3 L = u.amb.rgb * (0.5 + 0.4 * max(n.y, 0.0) + 0.25 * abs(n.x)), S = vec3(0.0), E = vec3(0.0);
    vec3 V = normalize(u.cam.xyz - wp); vec2 org = wp.xz + n.xz * 0.06;
    int nl = int(u.info.x);
    for (int i = 0; i < nl; i++) {
        vec3 d = u.lp[i].xyz - wp; float dist = length(d); vec3 l = d / max(dist, 1e-3);
        float att = (1.0 / (1.0 + dist * dist * 0.05)) * (1.0 - smoothstep(u.lp[i].w * 0.6, u.lp[i].w, dist)); if (att < 0.002) continue;
        if (vis(org, u.lp[i].xz) <= 0.0) continue;
        L += u.lc[i].rgb * max(dot(n, l), 0.0) * att; vec3 hv = normalize(l + V); S += u.lc[i].rgb * pow(max(dot(n, hv), 0.0), rough) * spec * att;
    }
    int np = int(u.info.y);
    for (int i = 0; i < np; i++) {
        vec3 d = wp - u.pg[i].xyz; float r = length(d), x = (r - u.pg[i].w) / u.pc[i].y;
        float band = (exp(-x * x) + (x < 0.0 ? exp(x * 0.5) * 0.05 : 0.0)) * u.pc[i].x; if (band < 0.003) continue;
        if (vis(org, u.pg[i].xz) <= 0.0) continue;
        float rim = 0.3 + 0.7 * pow(1.0 - abs(dot(n, normalize(-d))), 2.0); float lines = 0.75 + 0.25 * step(0.5, fract(wp.y * 5.0));
        E += vec3(0.22, 0.8, 1.0) * band * rim * lines;
    }
    o = vec4(base * L + S + E * (0.5 + 0.8 * dot(base, vec3(0.33))), 1.0);
}
