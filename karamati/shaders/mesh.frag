#version 450
// kinds: 0 toy, 1 ground, 2 blob shadow, 3 the ball, 4 ground decal (blanket, road, pond...), 5 golden toy
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 par; } pc;
layout(location = 0) in vec3 vW;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec4 vP;
layout(location = 4) in vec3 vL;
layout(location = 5) in vec2 vS;
layout(location = 0) out vec4 outC;

float checker(vec2 p) {   // iq's box-filtered checker: no shimmer at the horizon
    vec2 w = fwidth(p) + 1e-4;
    vec2 i = 2.0 * (abs(fract((p - 0.5 * w) * 0.5) - 0.5) - abs(fract((p + 0.5 * w) * 0.5) - 0.5)) / w;
    return 0.5 - 0.5 * i.x * i.y;
}
float aa(float e, float x) { float w = fwidth(x) + 1e-5; return smoothstep(e - w, e + w, x); }
float dots(vec2 p, float r) { vec2 c = fract(p) - 0.5; float d = length(c); return 1.0 - aa(r, d); }
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
float lineAA(float x, float w) { float f = abs(fract(x) - 0.5) * 2.0; return aa(1.0 - w, f); }   // thin lines at integer x
float cells(vec2 p, out float id) {   // distance to the nearest of a jittered grid of points (for craters, bubbles)
    vec2 i = floor(p), f = fract(p); float best = 9.0; id = 0.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 g = vec2(x, y); vec2 o = vec2(hash(i + g), hash(i + g + 17.3)); float d = length(g + o - f); if (d < best) { best = d; id = hash(i + g + 5.1); } }
    return best;
}
// style: 0 candy checker, 1 agar jelly, 2 mown lawn, 3 kitchen tiles, 4 carpet, 5 sand, 6 wooden desk, 7 sea floor, 8 asphalt, 9 moon dust
float groundPat(vec2 p, int st) {
    if (st == 1) { float id; float c = cells(p * 1.3, id); return (1.0 - aa(0.12 + 0.1 * id, c)) * step(0.6, id) * 0.6 + vnoise(p * 3.0) * 0.15; }
    if (st == 2) { float s = aa(0.5, fract(p.x * 0.25)); return s * 0.55 + vnoise(p * 6.0) * 0.35; }
    if (st == 3) { float ch = checker(p); float g = max(lineAA(p.x, 0.06), lineAA(p.y, 0.06)); return mix(ch * 0.7, 1.0, g); }
    if (st == 4) { float sw = sin(p.x * 1.3 + sin(p.y * 0.9) * 1.6) * 0.5 + 0.5; return aa(0.55, sw) * 0.5 + step(0.7, hash(floor(p * 18.0))) * 0.2; }
    if (st == 5) { float rp = sin(p.x * 3.0 + vnoise(p * 0.7) * 5.0) * 0.5 + 0.5; return aa(0.8, rp) * 0.45 + step(0.85, hash(floor(p * 22.0))) * 0.25; }
    if (st == 6) { float row = floor(p.y * 0.5); float seamY = lineAA(p.y * 0.5, 0.04); float seamX = lineAA(p.x * 0.125 + hash(vec2(row, 3.0)), 0.015);
                   float grain = sin((p.y * 0.5 - row) * 40.0 + vnoise(vec2(p.x * 0.6, row)) * 6.0) * 0.5 + 0.5; return clamp(grain * 0.35 + max(seamY, seamX) * 0.9 + hash(vec2(row, 1.0)) * 0.2, 0.0, 1.0); }
    if (st == 7) { return vnoise(p * 1.5) * 0.4 + step(0.88, hash(floor(p * 14.0))) * 0.3; }
    if (st == 8) { return step(0.6, hash(floor(p * 25.0))) * 0.25 + vnoise(p * 0.8) * 0.3 + (1.0 - aa(0.03, abs(vnoise(p * 0.35) - 0.5))) * 0.5; }
    if (st == 9) { float id; float c = cells(p * 0.6, id); float rim = (1.0 - aa(0.32, abs(c - 0.36) * 4.0)) * step(0.45, id); float pit = 1.0 - aa(0.3, c); return clamp(pit * step(0.45, id) * 0.6 - rim * 0.0 + rim * 0.4 + vnoise(p * 2.0) * 0.3, 0.0, 1.0); }
    float ch = checker(p);
    float dt = dots(p * 2.0 + 0.5, 0.15);
    return ch * 0.8 + dt * 0.35 * (1.0 - ch);
}

vec3 decal(int pat, int shape, vec3 c1, vec3 c2, out float edgeShade) {
    vec2 uv = vL.xz;
    float ms = min(vS.x, vS.y);
    float ed = shape == 1 ? (0.5 - length(uv)) * 2.0 : min((0.5 - abs(uv.x)) * vS.x, (0.5 - abs(uv.y)) * vS.y) / ms;
    if (ed < 0.0) { edgeShade = -1.0; return vec3(0.0); }   // outside a round decal (drawn with premultiplied blending)
    edgeShade = 1.0 - (1.0 - aa(0.03, ed)) * 0.25;
    vec3 c = c1;
    if (pat == 0) { c = mix(c2, c1, aa(0.06, ed)); }
    else if (pat == 1) { vec2 q = uv * vS / (ms / 9.0); c = mix(c1, c2, checker(q)); c = mix(c * 0.85, c, aa(0.035, ed)); }
    else if (pat == 2) {   // road along x
        float y = abs(uv.y);
        float side = aa(0.38, y) * (1.0 - aa(0.43, y));
        float dash = (1.0 - aa(0.025, y)) * aa(0.45, fract(uv.x * vS.x / vS.y * 0.9));
        c = mix(c1 * (0.95 + 0.1 * vnoise(uv * vS * 2.0 / vS.y)), vec3(1.0), side);
        c = mix(c, c2, dash);
    }
    else if (pat == 3) {   // water
        float rr = length(uv) * 2.0;
        float rip = aa(0.85, fract(rr * 7.0 - pc.cam.w * 0.35)) * 0.12 * aa(0.15, ed);
        c = c1 + rip + 0.05 * vnoise(uv * 12.0 + pc.cam.w * 0.3);
        c = mix(vec3(1.0), c, aa(0.08, ed));
        c = mix(c2, c, aa(0.04, ed));
    }
    else if (pat == 4) { float s = aa(0.5, fract(uv.y * vS.y / ms * 7.0)); c = mix(c1, c2, s); c = mix(c * 0.8, c, aa(0.03, ed)); }
    else if (pat == 5) { float s = aa(0.5, fract(length(uv) * 2.0 * 6.0)); c = mix(c1, c2, s); c = mix(c2 * 0.8, c, aa(0.05, ed)); }
    else if (pat == 6) {   // lined paper
        float f = abs(fract(uv.y * vS.y / ms * 14.0) - 0.5) * 2.0;
        c = mix(c1, c2, aa(0.86, f) * 0.7);
        c = mix(c, vec3(1.0, 0.55, 0.65), 1.0 - aa(0.006, abs(uv.x + 0.35)));
        c = mix(c * 0.9, c, aa(0.02, ed));
    }
    else if (pat == 7) { vec2 q = floor(uv * vS / (ms * 0.03)); c = mix(c1, c2, step(0.86, hash(q)) * 0.6); c = mix(c * 0.92, c, aa(0.05, ed)); }
    return c;
}

void main() {
    float d = length(vW);
    float ft = clamp((d - pc.fog.w * 0.3) / (pc.fog.w * 0.7), 0.0, 1.0);
    ft = ft * ft * (3.0 - 2.0 * ft);
    vec3 fogc = pc.fog.rgb;
    int kind = int(vP.x + 0.5);
    if (pc.par.x > 0.0) {   // outline
        vec3 c = vC.rgb * vec3(0.3, 0.2, 0.4) + vec3(0.07, 0.03, 0.12);
        if (kind == 5) c = vec3(0.45, 0.25, 0.05);
        outC = vec4(mix(c, fogc, ft), 1.0);
        return;
    }
    if (kind == 2) {        // soft blob shadow, premultiplied
        float r = length(vL.xz) * 2.0;
        float a = (1.0 - smoothstep(0.45, 1.0, r)) * vC.a * (1.0 - ft);
        vec3 sc = vec3(0.32, 0.18, 0.45);
        outC = vec4(sc * a, a);
        return;
    }
    vec3 n = normalize(vN);
    vec3 v = -vW / max(d, 1e-20);
    if (dot(n, v) < 0.0 && kind != 1 && kind != 4) n = -n;
    vec3 sun = normalize(vec3(0.45, 0.8, -0.35));
    if (kind == 1 || kind == 4) {
        vec3 base;
        if (kind == 1) {
            vec2 wp = vW.xz + pc.cam.xz;
            float s0 = pc.par.y;
            int st = int(vC.a + 0.5) - 1;
            float a = groundPat(wp / s0, st);
            float b = groundPat(wp / (s0 * 4.0) + 0.37, st);
            float m = mix(a, b, pc.par.z);
            base = mix(vC.rgb, vP.yzw, m);
            if (st == 7) {   // dancing light on the sea floor
                vec2 q = wp / s0 * 0.7; float cz = abs(sin(q.x * 2.1 + sin(q.y * 1.7 + pc.cam.w * 0.8) * 1.5 + pc.cam.w * 0.5) + sin(q.y * 2.3 + sin(q.x * 1.3 - pc.cam.w * 0.6) * 1.5));
                base += vec3(0.25, 0.35, 0.3) * (1.0 - smoothstep(0.0, 0.25, cz)) * 0.7;
            }
            if (st == 1) base += vec3(0.08, 0.06, 0.02) * (1.0 - aa(0.05, abs(sin(length(wp / s0) * 0.3)))) ;
            float mac = vnoise(wp / (s0 * 9.0)), mac2 = vnoise(wp / (s0 * 37.0) + 3.1);
            base *= 0.9 + 0.2 * mac;
            base = mix(base, base * vec3(1.06, 1.04, 0.86), smoothstep(0.45, 0.75, mac2) * 0.6);
        } else {
            int code = int(vC.a + 0.5);
            float es;
            base = decal(code & 15, code >> 4, vC.rgb, vP.yzw, es);
            if (es < 0.0) { outC = vec4(0.0); return; }
            base *= es;
        }
        vec3 c = base * 1.08;
        outC = vec4(mix(c, fogc, ft), 1.0);
        return;
    }
    vec3 base = vC.rgb;
    if (kind == 3) {        // the ball: candy polka dots
        vec3 q = normalize(vL);
        float lat = acos(clamp(q.y, -1.0, 1.0)) / 3.14159 * 7.0;
        float lon = (atan(q.z, q.x) / 6.28318 + 0.5) * 14.0;
        float row = floor(lat);
        vec2 c = vec2(fract(lon + row * 0.5) - 0.5, fract(lat) - 0.5);
        float sp = sin(lat / 7.0 * 3.14159);
        c.x *= max(sp, 0.25) * 2.0;
        float dt = 1.0 - aa(0.26, length(c));
        base = mix(vC.rgb, vP.yzw, dt);
    }
    float gold = kind == 5 ? 1.0 : 0.0;
    if (kind == 5) {
        float l = dot(vC.rgb, vec3(0.3, 0.5, 0.2));
        base = mix(vec3(0.95, 0.62, 0.12), vec3(1.0, 0.92, 0.45), l);
    }
    // toon light: warm lit side, purple shadow side, a hard plastic glint and a soft rim
    float ndl = dot(n, sun);
    float lit = smoothstep(-0.04, 0.06, ndl);
    float hi = smoothstep(0.55, 0.62, ndl);
    vec3 shade = mix(vec3(0.6, 0.5, 0.88), vec3(1.02, 0.99, 0.95), lit) + hi * 0.1;
    vec3 amb = mix(vec3(0.86, 0.82, 1.0), vec3(1.0), n.y * 0.5 + 0.5);
    vec3 h = normalize(sun + v);
    float sp = pow(max(dot(n, h), 0.0), mix(70.0, 30.0, gold));
    float spec = smoothstep(0.45, 0.5, sp) * mix(0.32, 0.9, gold) * lit;
    float rim = smoothstep(0.6, 0.8, 1.0 - max(dot(n, v), 0.0)) * 0.22;
    vec3 c = base * shade * amb + spec + rim * vec3(1.0, 0.92, 1.0);
    if (kind == 5) {
        float band = pow(max(sin(dot(vL, vec3(3.0, 5.0, 2.0)) * 2.0 - pc.cam.w * 5.0), 0.0), 16.0);
        c += band * vec3(1.0, 0.95, 0.7) * 0.8;
    }
    outC = vec4(mix(c, fogc, ft), 1.0);
}
