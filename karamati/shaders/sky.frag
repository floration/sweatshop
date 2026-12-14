#version 450
// right/up/fwd: camera axes, .w of right/up = tan of the half field of view, fwd.w = time.
// A gradient, a slow sunburst, puffy toon clouds drifting on a plane above, and two rows of pastel hills on the horizon.
layout(push_constant) uniform PC { vec4 right; vec4 up; vec4 fwd; vec4 top; vec4 hor; vec4 sun; } pc;
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 outC;
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 5; i++) { s += a * vnoise(p); p = p * 2.03 + vec2(1.7, 9.2); a *= 0.5; } return s; }
float aa(float e, float x) { float w = fwidth(x) + 1e-5; return smoothstep(e - w, e + w, x); }
void main() {
    vec3 d = normalize(pc.fwd.xyz + pc.right.xyz * vNdc.x * pc.right.w - pc.up.xyz * vNdc.y * pc.up.w);
    float t = pc.fwd.w;
    float h = clamp(d.y, 0.0, 1.0);
    vec3 hor = pc.hor.rgb, top = pc.top.rgb;
    vec3 c = mix(hor, top, pow(h, 0.55));
    int st = int(pc.top.w + 0.5);
    float az0 = atan(d.x, d.z);
    // style 1: space. 2: underwater. 3: under the microscope. 4: indoors. 5: night. 0: a sunny day (below)
    if (st == 1 || st == 5) {
        vec2 sp = vec2(az0 * 60.0, d.y * 90.0); vec2 ci = floor(sp); float hs = hash(ci); vec2 o = fract(sp) - 0.5 - (vec2(hash(ci + 3.1), hash(ci + 7.7)) - 0.5) * 0.6;
        float star = (1.0 - smoothstep(0.02, 0.09 + 0.08 * step(0.97, hs), length(o))) * step(0.9, hs) * (0.6 + 0.4 * sin(t * (1.0 + hs * 3.0) + hs * 40.0));
        float above = smoothstep(-0.05 - pc.sun.w, 0.05, d.y);
        if (st == 1) {
            float neb = fbm(vec2(az0 * 2.0, d.y * 3.0) + 4.0); c += vec3(0.35, 0.12, 0.45) * smoothstep(0.45, 0.8, neb) * 0.7 + vec3(0.1, 0.25, 0.45) * smoothstep(0.5, 0.85, fbm(vec2(az0 * 3.0, d.y * 4.0) + 11.0)) * 0.5;
            c += star * vec3(1.0, 0.95, 0.85);
            // a big ringed planet and a little blue one
            vec3 pd = normalize(vec3(0.6, 0.35, 0.7)); float pa = acos(clamp(dot(d, pd), -1.0, 1.0)); float pl = 1.0 - aa(0.16, pa);
            vec3 pcl = mix(vec3(0.95, 0.6, 0.35), vec3(1.0, 0.85, 0.55), sin(dot(d, vec3(0, 1, 0.3)) * 70.0) * 0.5 + 0.5) * (0.65 + 0.35 * dot(d - pd, normalize(vec3(-1, 1, 0))) * 6.0);
            c = mix(c, pcl, pl);
            vec3 rn = normalize(vec3(0.15, 1.0, -0.2)); float rd = dot(d - pd, rn), rr = length(d - pd - rn * rd);
            float ring = (1.0 - aa(0.004, abs(rd))) * aa(0.2, rr) * (1.0 - aa(0.29, rr)) * (pl > 0.5 && dot(d - pd, vec3(0, 1, 0)) > 0.0 ? 0.0 : 1.0);
            c = mix(c, vec3(1.0, 0.9, 0.7), ring * 0.8);
            vec3 bd = normalize(vec3(-0.7, 0.25, 0.4)); c = mix(c, mix(vec3(0.3, 0.6, 1.0), vec3(0.5, 0.9, 0.6), step(0.55, fbm(d.xy * 40.0))), 1.0 - aa(0.05, acos(clamp(dot(d, bd), -1.0, 1.0))));
            outC = vec4(c, 1.0); return;
        }
        c += star * vec3(1.0, 0.97, 0.85) * above * smoothstep(0.05, 0.3, d.y);
        vec3 md = normalize(vec3(-0.4, 0.45, 0.8)); float ma = acos(clamp(dot(d, md), -1.0, 1.0));
        c = mix(c, vec3(1.0, 0.97, 0.82) * (0.9 + 0.1 * vnoise(d.xy * 90.0)), 1.0 - aa(0.07, ma)); c += vec3(0.5, 0.5, 0.7) * exp(-ma * 8.0) * 0.25;
    }
    if (st == 2) {   // underwater: light from above, god rays, rising bubbles
        c = mix(hor, top, smoothstep(-0.2, 0.9, d.y));
        float ray = smoothstep(0.55, 1.0, sin(az0 * 9.0 + t * 0.2) * sin(az0 * 5.0 - t * 0.13) * 0.5 + 0.5) * smoothstep(-0.1, 0.6, d.y);
        c += vec3(0.4, 0.7, 0.7) * ray * 0.25;
        c = mix(c, vec3(0.85, 1.0, 1.0), smoothstep(0.92, 1.0, d.y) * 0.5);
        vec2 bp = vec2(az0 * 25.0, d.y * 30.0 - t * 0.8); vec2 bi = floor(bp); float bh = hash(bi); vec2 bo = fract(bp) - 0.5 - (vec2(hash(bi + 1.3), 0.0) - 0.5) * 0.6;
        float bub = step(0.85, bh) * (1.0 - aa(0.12, length(bo))) * aa(0.07, length(bo)); c += bub * 0.4;
        c = mix(c, hor * 0.85, smoothstep(0.05, -0.2, d.y + pc.sun.w));
        outC = vec4(c, 1.0); return;
    }
    if (st == 3) {   // microscope: a lit circle of view with blurry floaty blobs
        float glow = pow(max(d.y, 0.0), 0.7); c = mix(hor, top, glow);
        vec2 bp = vec2(az0 * 3.0 + t * 0.01, d.y * 4.0); float id; vec2 i = floor(bp * 2.0), f = fract(bp * 2.0); float best = 9.0;
        for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 g = vec2(x, y); vec2 o = vec2(hash(i + g), hash(i + g + 7.0)); best = min(best, length(g + o - f) / (0.4 + hash(i + g + 2.0) * 0.6)); }
        c += vec3(0.25, 0.3, 0.2) * (1.0 - smoothstep(0.2, 0.5, best)) * 0.6;
        c = mix(c, vec3(1.0, 1.0, 0.95), smoothstep(0.6, 1.0, d.y) * 0.4);
        c *= 0.75 + 0.25 * smoothstep(-0.3, 0.3, d.y);
        outC = vec4(c, 1.0); return;
    }
    if (st == 4) {   // indoors: striped wallpaper on far walls, a ceiling with round lamps
        float wall = d.y < 0.35 ? 1.0 : 0.0;
        vec3 wp = mix(hor, hor * 0.88, aa(0.5, fract(az0 * 24.0 / 6.28318 * 4.0)));
        wp = mix(wp, wp * 0.92 + vec3(0.06, 0.03, 0.05), (1.0 - aa(0.15, length(fract(vec2(az0 * 16.0, d.y * 20.0)) - 0.5))) * 0.6);
        vec3 ceil_ = top * (0.9 + 0.1 * smoothstep(0.35, 1.0, d.y));
        vec2 cp = d.xz / max(d.y, 0.05) * 1.2; float lamp = 1.0 - aa(0.18, length(fract(cp) - 0.5));
        ceil_ = mix(ceil_, vec3(1.0, 0.98, 0.88), lamp * smoothstep(0.35, 0.5, d.y));
        c = mix(wp, ceil_, aa(0.35, d.y));
        c = mix(c, c * 0.7 + vec3(0.12, 0.08, 0.05), aa(0.3, d.y) * (1.0 - aa(0.33, d.y)));   // a picture rail
        float skirt = 1.0 - aa(0.02, d.y + pc.sun.w); c = mix(c, vec3(1.0, 0.98, 0.96), skirt * 0.8);
        outC = vec4(c, 1.0); return;
    }
    if (st == 6) {   // sunburst: big candy-coloured rays turning slowly around a point above the horizon, for staged scenes
        vec3 fc = normalize(vec3(pc.fwd.x, 0.0, pc.fwd.z) + vec3(0.0, 0.25, 0.0));
        vec3 ax = normalize(cross(fc, vec3(0, 1, 0))), ay = cross(ax, fc);
        float ang = atan(dot(d, ay), dot(d, ax)), rr = acos(clamp(dot(d, fc), -1.0, 1.0));
        float ray = aa(0.0, sin(ang * 12.0 + t * 0.25));
        c = mix(mix(top, hor, 0.35), top, ray);
        c = mix(c, vec3(1.0, 0.98, 0.9), (1.0 - aa(0.12, rr)) * 0.9);
        c = mix(c, c * 0.8 + vec3(0.1, 0.05, 0.15) * 0.2, smoothstep(0.5, 1.4, rr) * 0.5);
        outC = vec4(c, 1.0); return;
    }
    vec3 sd = normalize(pc.sun.xyz);
    float a = atan(dot(d, normalize(cross(sd, vec3(0, 1, 0)))), dot(d, vec3(0, 1, 0) - sd * sd.y));
    float sdot = max(dot(d, sd), 0.0);
    float day = st == 0 ? 1.0 : 0.0;
    float rays = smoothstep(-0.2, 0.2, sin(a * 14.0 + t * 0.15)) * 0.05 * pow(sdot, 3.0);
    c += rays * vec3(1.0, 0.95, 0.7) * day;
    c = mix(c, vec3(1.0, 0.97, 0.78), smoothstep(0.9975, 0.9985, sdot) * day);
    c += pow(sdot, 40.0) * 0.3 * vec3(1.0, 0.85, 0.6) * day;
    // clouds
    if (d.y > 0.0) {
        vec2 cp = d.xz / (d.y + 0.12) * 1.3 + vec2(t * 0.012, t * 0.005);
        float n = fbm(cp * 0.55);
        float n2 = fbm(cp * 0.55 + vec2(0.06, 0.09));
        float cov = aa(0.56, n) * smoothstep(0.0, 0.1, d.y);
        vec3 shadeC = mix(mix(hor, vec3(0.85, 0.8, 1.0), 0.5), vec3(1.0, 0.99, 1.0), aa(0.6, n2 + 0.05));
        c = mix(c, shadeC * (st == 5 ? 0.35 : 1.0), cov * (st == 5 ? 0.5 : 0.95));
    }
    // hills, far then near
    float az = atan(d.x, d.z);
    float h1 = 0.045 + 0.03 * sin(az * 3.0 + 1.0) + 0.016 * sin(az * 7.0 + 2.0) + 0.008 * sin(az * 17.0);
    float h2 = 0.022 + 0.017 * sin(az * 5.0 + 4.0) + 0.01 * sin(az * 11.0 + 0.5) + 0.004 * sin(az * 29.0);
    vec3 farC = mix(hor, vec3(0.72, 0.7, 0.95), 0.3), nearC = mix(hor, vec3(0.6, 0.78, 0.8), 0.42);
    // the little world curves away, so its edge sits below eye level (sun.w): the hills stand on that edge
    float y = d.y + pc.sun.w;
    c = mix(c, hor, smoothstep(0.0, -0.15, d.y) * 0.5);
    c = mix(c, farC, 1.0 - aa(h1 * 1.6, y));
    c = mix(c, nearC, 1.0 - aa(h2 * 1.4, y));
    float h3 = 0.012 + 0.01 * sin(az * 4.0 + 2.5) + 0.006 * sin(az * 9.0 + 1.0) + 0.003 * sin(az * 23.0);
    vec3 lowC = mix(hor, vec3(0.62, 0.84, 0.72), 0.45);
    c = mix(c, lowC, 1.0 - aa(h3, y));
    c = mix(c, hor, smoothstep(0.03, -0.01, y) * 0.6);
    outC = vec4(c, 1.0);
}
