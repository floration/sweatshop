#version 450
// Every shape is a signed-distance quad. prm.x picks the shape:
// 0 flat, 1 bevelled rounded box, 2 shiny orb, 3 sunken groove ring, 4 additive glow, 5 the sky, 6 the sky trackball,
// 7 play triangle, 8 tube (font strokes), 9 playhead sweep, 10 soft drop shadow.
layout(push_constant) uniform P { vec4 res; vec4 skyTop; vec4 skyBot; vec4 sun; } p;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 col;
layout(location = 2) flat in vec4 col2;
layout(location = 3) flat in vec4 prm;
layout(location = 4) in vec2 px;
layout(location = 0) out vec4 o;

float sdRBox(vec2 q, vec2 b, float r) { vec2 d = abs(q) - b + r; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - r; }
float hash(vec2 q) { return fract(sin(dot(q, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 x) {
    vec2 i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 x) { float s = 0.0, a = 0.5; for (int i = 0; i < 5; i++) { s += a * vnoise(x); x = x * 2.03 + vec2(1.7, 9.2); a *= 0.5; } return s; }
vec4 pm(vec3 c, float a) { return vec4(c * a, a); }
float discA(float r) { float aa = max(fwidth(r), 1e-4); return clamp((1.0 - r) / aa + 0.5, 0.0, 1.0); }
const vec3 LIGHT = vec3(-0.45, -0.65, 0.62);
vec3 hsv2rgb(vec3 c) { vec3 q = abs(fract(c.xxx + vec3(0.0, 2.0 / 3.0, 1.0 / 3.0)) * 6.0 - 3.0); return c.z * mix(vec3(1.0), clamp(q - 1.0, 0.0, 1.0), c.y); }
// "paints" after ggpaint's shader paints: animated surfaces that live on the beads, the ring orbs and the band
vec3 paintCol(int id, vec3 base, vec3 n, vec2 q) {
    float T = p.res.z;
    if (id == 1) return hsv2rgb(vec3(fract(q.x * 0.003 + q.y * 0.003 - T * 0.5), 0.7, 1.0));
    if (id == 2) { float f = vnoise(q * 0.07 + vec2(0.0, T * 5.0)) * 0.7 + 0.3 * (0.5 - n.y * 0.5); return mix(vec3(0.75, 0.1, 0.03), vec3(1.0, 0.85, 0.3), clamp(f * 1.3 - 0.1, 0.0, 1.0)); }
    if (id == 3) { float v = sin(q.x * 0.05 + T * 2.0) + sin(q.y * 0.05 + T * 1.3) + sin((q.x + q.y) * 0.035 + T * 1.7); return mix(base, 0.5 + 0.5 * cos(v * 1.5 + vec3(0.0, 2.0, 4.0)), 0.75); }
    if (id == 4) { float sp = step(0.965, hash(floor(q / 2.5) + floor(T * 10.0))); return base * 0.75 + vec3(sp * 1.6); }
    if (id == 5) { float e = smoothstep(-0.25, 0.25, -n.y + 0.18 * sin(n.x * 9.0 + T)); return mix(vec3(0.12, 0.1, 0.16), vec3(0.95, 0.97, 1.0), e) * mix(vec3(1.0), base, 0.3); }
    if (id == 6) { vec2 cell = floor(n.xy * 5.0); float b = hash(cell + floor(T * 4.0)); return hsv2rgb(vec3(fract(b * 3.7 + T * 0.1), 0.6, 0.35 + 1.0 * b)); }
    if (id == 7) { float st = step(0.5, fract((q.x + q.y) * 0.03 - T * 0.8)); return mix(base, vec3(1.0), st * 0.8); }
    return base;
}

vec3 orbShade(vec3 n, vec3 base) {
    vec3 L = normalize(LIGHT);
    float df = max(dot(n, L), 0.0);
    float sp = pow(max(dot(reflect(-L, n), vec3(0.0, 0.0, 1.0)), 0.0), 28.0);
    float rim = pow(1.0 - n.z, 2.5);
    vec3 c = base * (0.22 + 0.9 * df) + vec3(sp) * 0.75 + base * rim * 0.45;
    c += vec3(0.5, 0.6, 0.8) * max(n.y, 0.0) * 0.08;
    return c;
}

void main() {
    int t = int(prm.x + 0.5);
    if (t == 0) { o = pm(col.rgb, col.a); return; }
    if (t == 1) {
        vec2 hs = prm.zw; vec2 q = uv * hs; float d = sdRBox(q, hs, min(prm.y, min(hs.x, hs.y)));
        float aa = max(fwidth(d), 1e-3); float a = clamp(0.5 - d / aa, 0.0, 1.0) * col.a;
        if (a <= 0.0) discard;
        float bev = max(2.0, p.res.w * 4.0);
        float e = clamp(-d / bev, 0.0, 1.0);
        vec2 g = vec2(dFdx(d), dFdy(d)); float gl = length(g); g = gl > 1e-5 ? g / gl : vec2(0.0);
        float l = dot(g, normalize(vec2(-1.0, -1.4)));
        float sg = col2.a > 0.5 ? 1.0 : -1.0;
        float rk = 1.0 - e;
        vec3 c = col.rgb * (1.0 + sg * l * rk * 0.7);
        c += col2.rgb * rk * max(sg * l, 0.0) * 0.28;
        c *= mix(0.45, 1.0, clamp(-d / 1.6, 0.0, 1.0));
        if (sg < 0.0) c *= 0.8 + 0.2 * e;
        o = pm(c, a); return;
    }
    if (t == 2) {
        float r = length(uv); float a = discA(r) * col.a; if (a <= 0.0) discard;
        vec3 n = vec3(uv, sqrt(max(0.0, 1.0 - r * r)));
        vec3 base = prm.z > 0.5 ? paintCol(int(prm.z + 0.5), col.rgb, n, px) : col.rgb;
        vec3 c = orbShade(n, base);
        c = mix(c, col2.rgb * (0.65 + 0.55 * n.z), prm.y) + vec3(pow(n.z, 6.0)) * 0.25 * prm.y;
        o = pm(c, a); return;
    }
    if (t == 3) {
        float r = length(uv); float ri = prm.y; float aa = max(fwidth(r), 1e-4);
        float a = clamp((1.0 - r) / aa + 0.5, 0.0, 1.0) * clamp((r - ri) / aa + 0.5, 0.0, 1.0) * col.a;
        if (a <= 0.0) discard;
        float k = (r - ri) / (1.0 - ri);
        vec2 dir = uv / max(r, 1e-4);
        float l = dot(dir, normalize(vec2(-1.0, -1.3)));
        float wallIn = 1.0 - smoothstep(0.0, 0.22, k), wallOut = smoothstep(0.78, 1.0, k);
        vec3 c = col.rgb * (0.8 + 0.2 * sin(k * 3.14159));
        c *= 1.0 + l * wallIn * 0.9 - l * wallOut * 0.9;
        c += col2.rgb * pow(1.0 - abs(k - 0.5) * 2.0, 3.0) * 0.15;
        o = pm(c, a); return;
    }
    if (t == 4) {
        float r = length(uv); if (r >= 1.0) discard;
        float a = col.a * exp(-r * r * 5.0) * (1.0 - smoothstep(0.75, 1.0, r));
        o = vec4(col.rgb * a, 0.0); return;
    }
    if (t == 5) {
        vec2 q = px / p.res.xy; float time = p.res.z; float asp = p.res.x / p.res.y;
        vec3 c = mix(p.skyTop.rgb, p.skyBot.rgb, smoothstep(-0.1, 0.75, q.y));
        vec2 sp = p.sun.xy / p.res.xy; vec2 dd = (q - sp) * vec2(asp, 1.0); float sd = length(dd);
        c += p.sun.z * (vec3(1.0, 0.82, 0.55) * exp(-sd * 5.0) * 0.45 + vec3(1.0, 0.7, 0.45) * exp(-sd * 18.0) * 0.4);
        c = mix(c, vec3(1.0, 0.95, 0.85), p.sun.z * (1.0 - smoothstep(0.034, 0.04, sd)));
        float cl = fbm(vec2(q.x * asp * 2.5 + time * 0.006, q.y * 7.0 - time * 0.002));
        c += (cl - 0.5) * 0.16 * (1.0 - smoothstep(0.2, 0.7, q.y)) * (0.4 + p.sun.z);
        float x = q.x * asp;
        for (int i = 0; i < 3; i++) {
            float fi = float(i);
            float h = 0.6 + fi * 0.1 + 0.045 * sin(x * (1.6 + fi * 0.9) + fi * 2.3 + time * 0.003 * (fi + 1.0)) + 0.05 * (fbm(vec2(x * (2.2 + fi * 1.6) + fi * 13.0, fi * 3.1)) - 0.5);
            float m = smoothstep(h, h + 0.002, q.y);
            vec3 hc = mix(p.skyBot.rgb, p.skyTop.rgb * 0.35, 0.35 + fi * 0.25) * (1.0 - 0.2 * fi);
            hc = mix(hc, p.skyBot.rgb, p.sun.w * (0.55 - fi * 0.17));
            hc += p.sun.z * vec3(1.0, 0.8, 0.6) * 0.08 * exp(-abs(q.y - h) * 40.0);
            c = mix(c, hc, m);
        }
        c *= 1.0 - 0.35 * pow(length((q - 0.5) * vec2(1.0, 1.2)), 2.0);
        c += (hash(px + fract(time) * 37.0) - 0.5) / 128.0;
        o = vec4(c, 1.0); return;
    }
    if (t == 6) {
        float r = length(uv); float a = discA(r) * col.a; if (a <= 0.0) discard;
        float z = sqrt(max(0.0, 1.0 - r * r));
        vec3 n = vec3(uv, z);
        vec3 m = vec3(uv.x, -uv.y, z);
        float cp = cos(prm.z), sp = sin(prm.z); m = vec3(m.x, m.y * cp - m.z * sp, m.y * sp + m.z * cp);
        float cy = cos(prm.y), sy = sin(prm.y); m = vec3(m.x * cy + m.z * sy, m.y, -m.x * sy + m.z * cy);
        float lon = atan(m.x, m.z) / (3.14159265 / 6.0), lat = asin(clamp(m.y, -1.0, 1.0)) / (3.14159265 / 8.0);
        float lw = fwidth(lon) * 1.1, tw = fwidth(lat) * 1.1;
        float gl = 1.0 - smoothstep(0.0, lw, abs(fract(lon + 0.5) - 0.5) - lw * 0.3);
        float gt = 1.0 - smoothstep(0.0, tw, abs(fract(lat + 0.5) - 0.5) - tw * 0.3);
        float grid = max(gl, gt) * smoothstep(0.0, 0.35, z);
        vec3 c = orbShade(n, col.rgb);
        c = mix(c, col2.rgb * (0.5 + 0.7 * z), grid * 0.7);
        o = pm(c, a); return;
    }
    if (t == 7) {
        vec2 q = uv;
        float d1 = -0.5 - q.x;
        float d2 = dot(q - vec2(0.75, 0.0), normalize(vec2(0.7, 1.25)));
        float d3 = dot(q - vec2(0.75, 0.0), normalize(vec2(0.7, -1.25)));
        float d = max(d1, max(d2, d3)); float aa = max(fwidth(d), 1e-4);
        float a = clamp(0.5 - d / aa, 0.0, 1.0) * col.a;
        o = pm(col.rgb, a); return;
    }
    if (t == 8) {
        vec2 hs = prm.zw; vec2 q = uv * hs; float r = prm.y; float d = sdRBox(q, hs, r);
        float aa = max(fwidth(d), 1e-3); float a = clamp(0.5 - d / aa, 0.0, 1.0) * col.a;
        if (a <= 0.0) discard;
        float h = clamp(-d / max(r, 1e-3), 0.0, 1.0);
        vec3 c = col.rgb * (0.5 + 0.55 * sqrt(h)) + vec3(1.0) * pow(h, 5.0) * 0.22 * col2.a;
        o = pm(c, a); return;
    }
    if (t == 9) {
        float r = length(uv); if (r > 1.0 || r < prm.z) discard;
        float ang = atan(uv.y, uv.x);
        float da = mod(prm.y - ang, 6.2831853);
        float tr = exp(-da * 3.2) * 0.8 + smoothstep(0.025, 0.0, da) * 0.9;
        float edge = smoothstep(1.0, 0.985, r) * smoothstep(prm.z, prm.z + 0.02, r);
        float a = col.a * tr * edge;
        o = vec4(col.rgb * a, 0.0); return;
    }
    if (t == 10) {
        vec2 hs = prm.zw; vec2 q = uv * hs; float d = sdRBox(q, hs, min(prm.y, min(hs.x, hs.y)));
        float b = max(col2.x, 1.0);
        float a = col.a * (1.0 - smoothstep(-b, b, d));
        o = vec4(0.0, 0.0, 0.0, a); return;
    }
    o = vec4(1.0, 0.0, 1.0, 1.0);
}
