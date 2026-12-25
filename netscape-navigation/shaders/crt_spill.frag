#version 450
#extension GL_GOOGLE_include_directive : require
// How much screen light arrives at the bezel, 96 x 72 dots over the cabinet: the whole screen is one large lamp, cut into 432 small
// ones, and every place adds them all up with the right angles and distances. That keeps red next to red and blue next to blue.
// The frame knows from its baked picture how far each of its dots is turned toward this light. texA = the light picture.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

void main() {
    vec2 p = (gl_FragCoord.xy / vec2(96.0, 72.0) - 0.5) * 2.0 * (vec2(ASP, 1.0) + 0.35);
    vec2 h = vec2(ASP, 1.0) * 0.985, e = clamp(p, -h, h), out_ = p - e; float far = length(out_);
    vec2 dir = far > 1e-4 ? out_ / far : normalize(p);
    vec3 n = normalize(vec3(-dir, 0.25)), at = vec3(e + dir * max(far, 0.030), mix(glassZ(p), -0.035, 0.55)), sum = vec3(0);
    const ivec2 N = ivec2(24, 18); vec2 cell = 2.0 * LITBOX / vec2(N); float area = cell.x * cell.y;
    for (int j = 0; j < N.y; j++) for (int i = 0; i < N.x; i++) {
        vec2 uv = (vec2(i, j) + 0.5) / vec2(N), s = (uv - 0.5) * 2.0 * LITBOX; float z = -dot(s, s) * 0.5 / m.tube.x;
        vec3 d = at - vec3(s, z); float r2 = dot(d, d) + area * 0.12; d /= sqrt(r2);
        float a = max(dot(normalize(vec3(s / m.tube.x, 1.0)), d) + 0.10, 0.0) * max(-dot(n, d), 0.0);   // 0.10: the light also comes out of the side of the thick glass
        sum += textureLod(texA, uv, 0.0).rgb * (a / r2);
    }
    o = vec4(sum * area / PI, 1);
}
