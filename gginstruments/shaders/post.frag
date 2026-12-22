#version 460
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
layout(set = 1, binding = 0) uniform sampler2D scene; layout(set = 1, binding = 1) uniform sampler2D bloom;
layout(push_constant) uniform Push { vec4 a; vec4 b; vec4 c; vec4 d; };   // a: time, dim
float h(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
void main() {
    vec3 c = texture(scene, uv).rgb + texture(bloom, uv).rgb * 0.35; c *= 1.05; c = (c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14); c = pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2));
    vec2 q = uv - 0.5; c *= 1.0 - dot(q, q) * 0.35; c = mix(c, vec3(0.13, 0.16, 0.18), a.y); o = vec4(c + (h(uv * 997.0 + a.x) - 0.5) / 200.0, 1);
}
