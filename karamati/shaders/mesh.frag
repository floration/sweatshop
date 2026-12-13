#version 450
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 par; } pc;
layout(location = 0) in vec3 vW;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec4 vP;
layout(location = 4) in vec3 vL;
layout(location = 0) out vec4 outC;

// iq's box-filtered checker: no shimmer at the horizon
float checker(vec2 p) {
    vec2 w = fwidth(p) + 1e-4;
    vec2 i = 2.0 * (abs(fract((p - 0.5 * w) * 0.5) - 0.5) - abs(fract((p + 0.5 * w) * 0.5) - 0.5)) / w;
    return 0.5 - 0.5 * i.x * i.y;
}
float dots(vec2 p) {
    vec2 c = fract(p) - 0.5;
    float r = length(c);
    float w = fwidth(r) + 1e-4;
    return 1.0 - smoothstep(0.16 - w, 0.16 + w, r);
}
float groundPat(vec2 p) {
    float ch = checker(p);
    float dt = dots(p * 2.0 + 0.5);
    return ch * 0.8 + dt * 0.35 * (1.0 - ch);
}

void main() {
    float d = length(vW);
    float ft = clamp((d - pc.fog.w * 0.3) / (pc.fog.w * 0.7), 0.0, 1.0);
    ft = ft * ft * (3.0 - 2.0 * ft);
    vec3 fogc = pc.fog.rgb;
    int kind = int(vP.x + 0.5);
    if (pc.par.x > 0.0) {   // outline
        vec3 c = vC.rgb * vec3(0.28, 0.2, 0.36) + vec3(0.06, 0.03, 0.1);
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
    if (!gl_FrontFacing) n = n;   // closed meshes, both sides drawn
    vec3 base = vC.rgb;
    if (kind == 1) {
        vec2 wp = vW.xz + pc.cam.xz;
        float s0 = pc.par.y;
        float a = groundPat(wp / s0);
        float b = groundPat(wp / (s0 * 4.0) + 0.37);
        float t = pc.par.z;
        float m = mix(a, b, t);
        base = mix(vC.rgb, vP.yzw, m);
        n = vec3(0, 1, 0);
    }
    if (kind == 3) {        // the ball: candy polka dots
        vec3 q = normalize(vL);
        float lat = acos(clamp(q.y, -1.0, 1.0)) / 3.14159 * 7.0;
        float lon = (atan(q.z, q.x) / 6.28318 + 0.5) * 14.0;
        float row = floor(lat);
        vec2 c = vec2(fract(lon + row * 0.5) - 0.5, fract(lat) - 0.5);
        float sp = sin(lat / 7.0 * 3.14159);
        c.x *= max(sp, 0.25) * 2.0;
        float r = length(c);
        float w = fwidth(r) + 1e-3;
        float dt = 1.0 - smoothstep(0.26 - w, 0.26 + w, r);
        base = mix(vC.rgb, vP.yzw, dt);
    }
    vec3 sun = normalize(vec3(0.45, 0.8, -0.35));
    float ndl = dot(n, sun);
    float lit = smoothstep(-0.08, 0.08, ndl) * 0.6 + smoothstep(0.55, 0.65, ndl) * 0.16;
    vec3 skyA = vec3(1.0, 0.97, 1.05), grA = vec3(0.78, 0.7, 0.9);
    vec3 amb = mix(grA, skyA, n.y * 0.5 + 0.5);
    vec3 v = -vW / max(d, 1e-20);
    float rim = pow(1.0 - max(dot(n, v), 0.0), 3.0) * 0.3;
    vec3 c = base * (0.52 + lit * 0.7) * amb + rim * vec3(1.0, 0.92, 0.85);
    if (kind == 1) c = base * (0.6 + 0.62 * (sun.y)) ;
    outC = vec4(mix(c, fogc, ft), 1.0);
}
