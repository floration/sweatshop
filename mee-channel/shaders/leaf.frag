#version 460
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 Nn; layout(location = 2) in vec2 uv; layout(location = 3) in vec3 col;
layout(location = 0) out vec4 o;
void main() {
    vec4 t = texture(atlas, uv); float a = clamp((t.a - 0.42) / max(fwidth(t.a), 1e-3) + 0.5, 0, 1); if (a < 0.02) discard;
    vec3 c = t.rgb * col; c *= c; vec3 N = normalize(Nn), V = normalize(S.cam.xyz - wp), L = S.sunD.xyz; float nl = dot(N, L), sh = shadowAt(wp, vec3(0));
    float back = pow(clamp(dot(-V, L), 0, 1), 3); c = mix(vec3(dot(c, vec3(.3,.6,.1))), c, 0.86); vec3 thru = c * vec3(1.05, 1.15, 0.55); vec3 r = c * ambient(N) * 1.15 + S.sunC.rgb * sh * (c * (0.35 + 0.45 * max(nl, 0)) + thru * (0.18 + 1.1 * back));
    o = vec4(r, a);
}
