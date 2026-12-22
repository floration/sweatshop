// common.glsl - shared by the 3D shaders. Included, never compiled on its own.
// right.w = fever (0..1), up.w = rain (0..1) + 10 * lantern level, fwd.w = heartbeat pulse + 10 * won
layout(push_constant) uniform P { mat4 vp; vec4 cam; vec4 right; vec4 up; vec4 fwd; } pc;

float hash13(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
float vnoise(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    float a = hash13(i), b = hash13(i + vec3(1,0,0)), c = hash13(i + vec3(0,1,0)), d = hash13(i + vec3(1,1,0));
    float e = hash13(i + vec3(0,0,1)), g = hash13(i + vec3(1,0,1)), h = hash13(i + vec3(0,1,1)), k = hash13(i + vec3(1,1,1));
    return mix(mix(mix(a, b, f.x), mix(c, d, f.x), f.y), mix(mix(e, g, f.x), mix(h, k, f.x), f.y), f.z) * 2.0 - 1.0;
}
float fbm(vec3 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { s += vnoise(p) * a; p = p * 2.07 + vec3(1.7, 9.2, 3.1); a *= 0.5; } return s; }
float fbm2(vec3 p) { return vnoise(p) * 0.65 + vnoise(p * 2.13 + 3.7) * 0.35; }
float cells(vec3 p) {
    vec3 i = floor(p), f = fract(p); float d = 8.0;
    for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec3 o = vec3(x, y, z); vec3 r = o + vec3(hash13(i + o), hash13(i + o + 17.0), hash13(i + o + 41.0)) - f; d = min(d, dot(r, r)); }
    return sqrt(d);
}

float won() { return pc.fwd.w > 5.0 ? 1.0 : 0.0; }
float pulse() { return pc.fwd.w - won() * 10.0; }
float fever() { return mod(pc.right.w, 2.0); }
float skyEye() { return floor(pc.right.w / 2.0) / 50.0; }   // right.w also carries 2 * (0..50) for how far the eye in the sky is open
float deep() { return floor(pc.up.w / 100.0) / 9.0; }   // up.w also carries 100 * (0..9) for how far into the Depths you are
float lampLvl() { return floor(mod(pc.up.w, 100.0) / 10.0); }
float rain() { return mod(pc.up.w, 10.0); }
// Faces pushing out of the meat, always turned to you. The vertex shader shapes them, the fragment shader paints them.
// facePose: xy across the face (x right, y up), z towards you; sd, up are those axes in the world.
vec3 facePose(vec3 nn, vec3 c, float id, out vec3 sd, out vec3 up) {
    vec3 g = normalize(pc.cam.xyz - c); up = normalize(vec3(0.02, 1.0, 0.01) - g * dot(g, vec3(0.02, 1.0, 0.01))); sd = cross(up, g);
    float a = sin(pc.cam.w * 0.4 + id) * 0.22; vec3 s2 = sd * cos(a) + up * sin(a); up = up * cos(a) - sd * sin(a); sd = s2; return vec3(dot(nn, sd), dot(nn, up), dot(nn, g));
}
float faceOpen(float d, float id) { float k = id >= 200.0 ? 0.55 : smoothstep(14.0, 4.0, d); return k * (0.62 + 0.38 * sin(pc.cam.w * (1.1 + fract(id * 0.37) * 1.3) + id)); }
float faceMouth(vec2 p, float op) { return length((p - vec2(0.0, -0.40 - op * 0.07)) / vec2(0.23 - 0.05 * op, 0.035 + 0.21 * op)); }   // under 1: inside the mouth
float faceH(vec2 p, float op) {
    float ax = abs(p.x), h = 0.10 * exp(-pow((p.y - 0.33) / 0.09, 2.0)) * smoothstep(0.62, 0.25, ax);
    h -= 0.21 * exp(-pow((ax - 0.27) / 0.14, 2.0) - pow((p.y - 0.14) / 0.12, 2.0));
    h += 0.25 * exp(-pow(p.x / (0.075 + 0.05 * smoothstep(0.1, -0.12, p.y)), 2.0)) * smoothstep(0.34, -0.10, p.y) * smoothstep(-0.24, -0.13, p.y);
    h += 0.10 * exp(-pow((ax - 0.43) / 0.17, 2.0) - pow((p.y + 0.08) / 0.15, 2.0)) - 0.13 * smoothstep(0.5, 0.95, ax);
    float m = faceMouth(p, op); return h - 0.30 * smoothstep(1.15, 0.5, m) + 0.06 * exp(-pow((m - 1.25) / 0.22, 2.0));
}
float tanX() { return 1.0 / length(vec3(pc.vp[0][0], pc.vp[1][0], pc.vp[2][0])); }
float tanY() { return 1.0 / length(vec3(pc.vp[0][1], pc.vp[1][1], pc.vp[2][1])); }

vec3 skyColor(vec3 d) {
    float t = pc.cam.w, pu = pulse(), w = won(), fv = fever(), rn = rain();
    float h = clamp(d.y, -1.0, 1.0);
    vec3 zen = mix(vec3(0.10, 0.01, 0.02), vec3(0.42, 0.22, 0.30), w);
    vec3 hor = mix(vec3(0.50, 0.12, 0.10), vec3(0.95, 0.70, 0.55), w);
    zen = mix(zen, vec3(0.03, 0.0, 0.0), fv * 0.7); hor = mix(hor, vec3(0.62, 0.05, 0.02), fv * 0.6);
    zen = mix(zen, vec3(0.05, 0.01, 0.01), rn * 0.6); hor = mix(hor, vec3(0.25, 0.05, 0.05), rn * 0.5);
    vec3 col = mix(hor, zen, pow(clamp(h, 0.0, 1.0), 0.55));
    if (h < 0.0) col = mix(hor, vec3(0.18, 0.02, 0.03), clamp(-h * 3.0, 0.0, 1.0));
    if (h > 0.02) {   // the sky is a membrane: veins, and clots drifting across it
        vec2 q = d.xz / (h + 0.15) * 1.6;
        float v = abs(fbm(vec3(q * 0.9, t * 0.02)));
        float v2 = abs(vnoise(vec3(q * 2.4 + 5.0, 1.0)));
        float lines = smoothstep(0.06, 0.0, v) * 0.9 + smoothstep(0.05, 0.0, v2) * 0.5;
        vec3 vc = vec3(0.30, 0.02, 0.05) * (1.0 + pu * 1.2 + fv * 1.5);
        col = mix(col, vc, lines * smoothstep(0.02, 0.25, h) * (0.75 + fv * 0.2));
        float cl = fbm(vec3(q * 0.35 + vec2(t * 0.01, 0.0), 3.0));
        col += vec3(0.25, 0.06, 0.05) * smoothstep(0.0, 0.5, cl) * smoothstep(0.0, 0.3, h) * (1.0 - rn * 0.7);
        col = mix(col, vec3(0.08, 0.0, 0.01), smoothstep(0.1, 0.5, cl) * rn * 0.8);
    }
    vec3 sd = normalize(vec3(0.35, 0.55, -0.75));
    float s = max(dot(d, sd), 0.0);
    float beat = pu * (1.0 + fv);
    col += vec3(1.0, 0.25, 0.2) * pow(s, 60.0) * (1.2 + beat * 1.5) * (1.0 - rn * 0.6) + vec3(0.6, 0.12, 0.1) * pow(s, 6.0) * (0.35 + beat * 0.4);
    col += vec3(0.2, 0.02, 0.02) * beat * 0.3;
    float oe = skyEye();
    if (oe > 0.01 && s > 0.6) {   // the sun was an eyelid
        vec3 ax = normalize(cross(vec3(0.0, 1.0, 0.0), sd)), ay = cross(sd, ax); vec2 p = vec2(dot(d, ax), dot(d, ay)) / s / 0.56; float apx = abs(p.x);
        float e = abs(p.y + vnoise(vec3(p * 2.5, t * 0.15)) * 0.05) - oe * 0.60 * max(1.0 - p.x * p.x, 0.0), rim = smoothstep(0.42, 0.02, e) * smoothstep(1.45, 0.85, apx) * min(oe * 2.0, 1.0);
        vec3 lid = mix(vec3(0.34, 0.03, 0.05), vec3(0.72, 0.20, 0.17), 0.5 + 0.5 * sin(e * 46.0 + vnoise(vec3(p * 3.0, 2.0)) * 3.0)); lid = mix(lid, vec3(0.20, 0.0, 0.05), smoothstep(0.06, 0.0, abs(vnoise(vec3(p * 4.0, 7.0)))) * 0.7); col = mix(col, lid * (0.7 + beat * 0.4), rim);
        if (e < 0.0) {
            vec2 g = p - vec2(0.06 * sin(floor(t * 1.3) * 2.1), -0.09 + 0.04 * sin(floor(t * 0.9) * 1.7)); float r = length(g), an = atan(g.y, g.x), lp = length(p);
            vec3 c = mix(vec3(0.95, 0.82, 0.68), vec3(0.62, 0.12, 0.10), smoothstep(0.30, 1.0, lp)); c = mix(c, vec3(0.50, 0.0, 0.02), smoothstep(0.07, 0.0, abs(vnoise(vec3(p * 4.0, 3.0)) + 0.35 * vnoise(vec3(p * 11.0, 5.0)))) * smoothstep(0.35, 0.75, lp));
            float R = 0.43; if (r < R) { float fb = vnoise(vec3(cos(an) * 9.0, sin(an) * 9.0, r * 5.0)) * 0.6 + vnoise(vec3(cos(an) * 22.0, sin(an) * 22.0, r * 9.0)) * 0.4; c = mix(vec3(1.0, 0.62, 0.10), vec3(0.42, 0.05, 0.01), clamp(smoothstep(0.14, R, r) + fb * 0.55, 0.0, 1.0)); c *= 1.0 - 0.85 * smoothstep(R - 0.06, R, r); }
            c = mix(vec3(0.01, 0.0, 0.0), c, smoothstep(0.0, 0.03, r - (0.15 + 0.03 * pu + 0.025 * vnoise(vec3(cos(an) * 3.0, sin(an) * 3.0, t * 0.7))))); c += vec3(0.8) * smoothstep(0.07, 0.03, length(p - vec2(-0.16, 0.17)));
            col = c * (0.25 + 0.75 * smoothstep(0.0, -0.20, e));
        }
    }
    return mix(col, vec3(0.085, 0.012, 0.018) * (1.0 + beat * 0.7), deep());
}
