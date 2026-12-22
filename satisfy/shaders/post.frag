#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 0, binding = 6) uniform sampler2D scene;
layout(location = 0) in vec2 ndc;
layout(location = 0) out vec4 o;
void main() {
    vec2 uv = ndc * 0.5 + 0.5; if (u.amb.w > 0.5) uv += vec2(sin(uv.y * 24.0 + u.cam.w * 2.0), cos(uv.x * 20.0 + u.cam.w * 1.7)) * 0.003;
    ivec2 sz = textureSize(scene, 0); vec3 c = texelFetch(scene, clamp(ivec2(uv * vec2(sz)), ivec2(0), sz - 1), 0).rgb;
    vec3 b = textureLod(scene, uv, 3.0).rgb * 0.4 + textureLod(scene, uv, 4.0).rgb * 0.35 + textureLod(scene, uv, 5.0).rgb * 0.25;
    c += max(b - 0.42, 0.0) * u.post.w;
    if (u.amb.w > 1.5) c = c * 0.35 + vec3(0.9, 0.28, 0.02); else if (u.amb.w > 0.5) c = c * vec3(0.45, 0.75, 1.0) + vec3(0.0, 0.02, 0.05);
    c = c * (1.0 + c * 0.12) / (1.0 + c * 0.32); c = pow(max(c, 0.0), vec3(0.86));
    float vg = dot(ndc, ndc); c *= 1.0 - 0.16 * vg; c = mix(c, vec3(0.55, 0.02, 0.02), u.skyA.w * clamp(vg * 0.6, 0.0, 0.8));
    float dt = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))); c += (dt - 0.5) / 160.0;
    o = vec4(c * u.post.z, 1);
}
