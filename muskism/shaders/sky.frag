#version 450
// Sky by altitude: blue air, black space, then tinted nebulae on the way to Mars, Jupiter, the galaxy and the throne.
layout(push_constant) uniform PC { vec4 a; vec4 b; } pc;   // a: vw, vh, time, camera altitude   b: cam x, cam y, pixels per metre, warp
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;

float hash(vec2 p) { p = fract(p * vec2(443.897, 441.423)); p += dot(p, p.yx + 19.19); return fract((p.x + p.y) * p.x); }

float stars(vec2 q, float keep) {
    vec2 c = floor(q); vec2 f = fract(q) - 0.5;
    float h = hash(c);
    if (h < keep) return 0.0;
    vec2 off = vec2(hash(c + 1.3), hash(c + 7.1)) - 0.5;
    float d = length(f - off * 0.6);
    return smoothstep(0.16, 0.0, d) * (0.4 + 0.6 * hash(c + 3.7));
}

void main() {
    vec2 px = uv * pc.a.xy;
    float alt = pc.b.y + (pc.a.y * 0.5 - px.y) / pc.b.z;
    float t = clamp(alt / 3000.0, 0.0, 1.0);
    vec3 c = mix(vec3(0.64, 0.86, 1.0), vec3(0.32, 0.58, 0.97), smoothstep(0.0, 0.35, t));
    c = mix(c, vec3(0.07, 0.11, 0.32), smoothstep(0.35, 1.0, t));
    float sp = smoothstep(3000.0, 9000.0, alt);
    c = mix(c, vec3(0.006, 0.008, 0.03), sp);

    float la = log(max(pc.a.w, 1.0)) / log(10.0);
    vec3 tint = vec3(0.0);
    tint += vec3(0.30, 0.06, 0.02) * smoothstep(4.8, 5.15, la) * (1.0 - smoothstep(5.45, 5.6, la));
    tint += vec3(0.30, 0.17, 0.04) * smoothstep(5.45, 5.6, la) * (1.0 - smoothstep(5.9, 6.05, la));
    tint += vec3(0.22, 0.06, 0.34) * smoothstep(5.9, 6.1, la) * (1.0 - smoothstep(6.3, 6.45, la));
    tint += vec3(0.40, 0.28, 0.02) * smoothstep(6.3, 6.47, la);
    tint += vec3(0.02, 0.05, 0.12) * smoothstep(3.8, 4.4, la);
    vec2 nq = px / pc.a.y * 2.6 + vec2(pc.b.x, pc.b.y) * 0.000004;
    float n = sin(nq.x * 1.7 + sin(nq.y * 2.3 + pc.a.z * 0.05)) * sin(nq.y * 1.3 + sin(nq.x * 1.9 - pc.a.z * 0.03));
    n = n * 0.5 + 0.5;
    c += tint * sp * (0.35 + 0.9 * n * n);

    vec2 cam = vec2(pc.b.x, -pc.b.y);
    float st = stars(px * 0.25 + cam * 0.0015, 0.965) + stars(px * 0.11 + cam * 0.0004, 0.975) * 1.3 + stars(px * 0.5 + cam * 0.004, 0.985) * 0.7;
    c += vec3(st) * mix(vec3(0.9, 0.95, 1.0), vec3(1.0, 0.9, 0.7), n) * sp;

    // reality distortion field: a gold pulse at the edges while warping
    float edge = length(uv - 0.5) * 1.4;
    c += vec3(0.9, 0.6, 0.15) * pc.b.w * smoothstep(0.5, 1.0, edge) * (0.25 + 0.15 * sin(pc.a.z * 9.0));
    o = vec4(c, 1.0);
}
