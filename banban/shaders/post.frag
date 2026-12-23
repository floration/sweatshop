#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 0, binding = 4) uniform sampler2D scene;
layout(location = 0) in vec2 ndc;
layout(location = 0) out vec4 o;
// pc.p: x square wipe 0..1, y white flash, z 16-bit color on/off, w aspect
void main() {
    vec2 uv = ndc * 0.5 + 0.5; vec2 sz = vec2(textureSize(scene, 0)); vec3 c = texture(scene, uv).rgb;
    if (pc.p.z > 0.5) { // the frame buffer had 5, 6 and 5 bits, with a 4x4 dither
        vec2 st = uv * sz - 0.5, f = fract(st); ivec2 b = ivec2(floor(st)); vec3 s = vec3(0.0); const float M[16] = float[16](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.); vec3 lv = vec3(31.0, 63.0, 31.0);
        for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { ivec2 t = clamp(b + ivec2(i, j), ivec2(0), ivec2(sz) - 1); vec3 x = clamp(texelFetch(scene, t, 0).rgb, 0.0, 1.0); float d = (M[(t.y & 3) * 4 + (t.x & 3)] + 0.5) / 16.0; x = min(floor(x * lv + d) / lv, vec3(1.0)); s += x * (i == 0 ? 1.0 - f.x : f.x) * (j == 0 ? 1.0 - f.y : f.y); } c = s; }
    vec2 e = 1.5 / sz; vec3 g = vec3(0.0); for (int i = 0; i < 8; i++) { float a = float(i) * 0.785; g += max(texture(scene, uv + vec2(cos(a), sin(a)) * e * 3.0).rgb - 0.82, 0.0); } c += g * 0.09;
    if (pc.p.x > 0.0) { vec2 q = abs(vec2(ndc.x * pc.p.w, ndc.y)); float r = (1.0 - pc.p.x) * (pc.p.w + 0.05); float d = max(q.x, q.y) - r; float rings = step(0.5, fract(log(max(max(q.x, q.y), 1e-3)) * 1.6)); vec3 w = mix(vec3(0.95, 0.42, 0.06), vec3(1.0, 0.55, 0.12), rings); c = mix(c, w, smoothstep(-0.004, 0.004, d)); }
    c = mix(c, vec3(1.0), pc.p.y); o = vec4(c, 1.0);
}
