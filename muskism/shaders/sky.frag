#version 450
// Sky: hazy horizon at eye level, deepening blue with height, black space, a sun that blooms,
// stars with parallax, and nebula tints on the way to Mars, Jupiter, the galaxy and the throne.
layout(push_constant) uniform PC { vec4 a; vec4 b; vec4 c; } pc;
// a: vw, vh, time, camera altitude   b: cam x, cam y, pixels per metre, warp   c: sun x, sun y (virtual px), horizon y, unused
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;

float hash(vec2 p) { p = fract(p * vec2(443.897, 441.423)); p += dot(p, p.yx + 19.19); return fract((p.x + p.y) * p.x); }
float stars(vec2 q, float keep) {
    vec2 c = floor(q); vec2 f = fract(q) - 0.5;
    float h = hash(c);
    vec2 off = vec2(hash(c + 1.3), hash(c + 7.1)) - 0.5;
    float d = length(f - off * 0.6);
    return step(keep, h) * smoothstep(0.18, 0.0, d) * (0.4 + 0.9 * hash(c + 3.7));
}

void main() {
    vec2 px = uv * pc.a.xy;
    float alt = pc.a.w;
    float e = (pc.c.z - px.y) / pc.a.y;
    float sp = smoothstep(2400.0, 9000.0, alt);
    vec3 zen = mix(vec3(0.20, 0.45, 0.92), vec3(0.04, 0.08, 0.30), smoothstep(400.0, 3000.0, alt));
    vec3 hor = mix(vec3(0.84, 0.90, 0.97), vec3(0.42, 0.62, 0.95), smoothstep(700.0, 3200.0, alt));
    vec3 c = mix(hor, zen, smoothstep(-0.05, 0.8, e));
    float sd = length(px - pc.c.xy) / pc.a.y;
    c += vec3(1.0, 0.72, 0.42) * 0.22 * exp(-sd * 2.2) * (1.0 - sp);
    c = mix(c, vec3(0.004, 0.006, 0.02), sp);

    float la = log(max(alt, 1.0)) / log(10.0);
    vec3 tint = vec3(0.02, 0.05, 0.12) * smoothstep(3.8, 4.4, la);
    tint += vec3(0.30, 0.06, 0.02) * smoothstep(4.8, 5.15, la) * (1.0 - smoothstep(5.45, 5.6, la));
    tint += vec3(0.30, 0.17, 0.04) * smoothstep(5.45, 5.6, la) * (1.0 - smoothstep(5.9, 6.05, la));
    tint += vec3(0.22, 0.06, 0.34) * smoothstep(5.9, 6.1, la) * (1.0 - smoothstep(6.3, 6.45, la));
    tint += vec3(0.40, 0.28, 0.02) * smoothstep(6.3, 6.47, la);
    vec2 nq = px / pc.a.y * 2.6 + vec2(pc.b.x, pc.b.y) * 0.000004;
    float n = sin(nq.x * 1.7 + sin(nq.y * 2.3 + pc.a.z * 0.05)) * sin(nq.y * 1.3 + sin(nq.x * 1.9 - pc.a.z * 0.03));
    n = n * 0.5 + 0.5;
    float n2 = sin(nq.x * 4.1 + n * 3.0) * sin(nq.y * 3.7 - n * 2.0) * 0.5 + 0.5;
    c += tint * sp * (0.3 + 0.9 * n * n + 0.4 * n2 * n);

    vec2 cam = vec2(pc.b.x, -pc.b.y);
    float st = stars(px * 0.25 + cam * 0.0015, 0.965) + stars(px * 0.11 + cam * 0.0004, 0.975) * 1.4 + stars(px * 0.5 + cam * 0.004, 0.985) * 0.8;
    float tw = 0.75 + 0.25 * sin(pc.a.z * 3.0 + px.x * 0.13 + px.y * 0.07);
    c += vec3(st * tw) * mix(vec3(0.85, 0.92, 1.0), vec3(1.0, 0.88, 0.7), n) * sp * 1.6;

    // the sun: a hot disc that the bloom pass turns into a glare
    float dsun = length(px - pc.c.xy);
    float sr = pc.a.y * 0.032;
    c += vec3(1.0, 0.93, 0.8) * (smoothstep(sr, sr * 0.85, dsun) * (3.0 + 3.0 * sp) + exp(-dsun / (pc.a.y * 0.05)) * (0.35 + 0.6 * sp));
    // warp: gold pulse at the edges
    float edge = length(uv - 0.5) * 1.4;
    c += vec3(0.9, 0.6, 0.15) * pc.b.w * smoothstep(0.5, 1.0, edge) * (0.25 + 0.15 * sin(pc.a.z * 9.0));
    o = vec4(c, 1.0);
}
