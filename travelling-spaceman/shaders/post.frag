#version 450
layout(set = 0, binding = 4) uniform sampler2D scene;
layout(set = 0, binding = 5) uniform sampler2D blA;
layout(set = 0, binding = 7) uniform sampler2D coc;
layout(set = 0, binding = 9) uniform sampler2D soft;
layout(push_constant) uniform PC { vec4 a, b; } pc; // a: fade, aspect, time, how many pixels a full blur reaches
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
float h(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
void main() {
    vec2 q = uv - 0.5; vec3 c = texture(scene, uv).rgb; if (pc.a.w > 0.0) c = mix(c, texture(soft, uv).rgb, smoothstep(0.3, 1.5, texture(coc, uv).r * pc.a.w)); c += texture(blA, uv).rgb * 0.85; c *= 1.0 - 0.45 * dot(q, q);
    c = max(c, 0.0); vec3 x = c * 0.95; x = (x * (2.35 * x + 0.10)) / (x * (2.20 * x + 0.72) + 0.16); c = clamp(x, 0.0, 1.0); c = pow(c, vec3(1.0 / 1.35)); // a print look: soft shoulder, colors kept
    float l = dot(c, vec3(0.3, 0.58, 0.12)); c = mix(vec3(l), c, 1.12); c += (h(gl_FragCoord.xy + fract(pc.a.z) * 91.0) - 0.5) * 0.018;
    if (pc.a.x > 0.0) { float r = length(q * vec2(pc.a.y, 1.0)), R = (1.0 - pc.a.x) * 1.15 * max(1.0, pc.a.y * 0.62); float e = fwidth(r); c = mix(c, vec3(0.055, 0.035, 0.10), smoothstep(R - e, R + e, r)); }
    o = vec4(c, 1.0);
}
