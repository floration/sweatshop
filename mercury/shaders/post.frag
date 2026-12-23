#version 460
layout(push_constant) uniform PC { vec4 a, b; } pc;   // a: time, darken, blur, bloom   b.xyz: tint
layout(set = 1, binding = 0) uniform sampler2D scene; layout(set = 1, binding = 1) uniform sampler2D bloom;
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
void main() {
    vec2 d = uv - 0.5; vec2 ca = d * dot(d, d) * 0.0035; vec3 c = vec3(textureLod(scene, uv + ca, 0).r, textureLod(scene, uv, 0).g, textureLod(scene, uv - ca, 0).b); vec3 b   // the lens splits colors a touch toward the corners
 = textureLod(bloom, uv, 0).rgb;
    if (pc.a.z > 0) { vec3 s = vec3(0); float a0 = hash(gl_FragCoord.xy) * 6.283; for (int i = 0; i < 48; i++) { float a = float(i) * 2.39996 + a0, r = sqrt((float(i) + 0.5) / 48.0) * 0.012 * pc.a.z; s += min(textureLod(scene, uv + vec2(cos(a), sin(a) * 1.78) * r, 0).rgb, vec3(4)); } c = mix(c, s / 48, min(1, pc.a.z * 2)); }
    c += b * 0.55 * pc.a.w; c *= 1 - dot(d, d) * 0.75; c *= 1 - pc.a.y;
    c = max(c * 0.92, 0); c = (c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14); // filmic curve
    c = pow(clamp(c, 0, 1), vec3(1 / 2.2)); c = mix(vec3(dot(c, vec3(.3, .59, .11))), c, 1.08); c += (hash(uv * 917.0 + fract(pc.a.x) * 61) - 0.5) / 160.0; o = vec4(c, 1);
}
