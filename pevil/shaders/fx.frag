#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 wp; layout(location=1) in vec3 uv; layout(location=2) in vec4 c;   // uv.z: 0 soft disc, 1 hard disc, 2 square
layout(location=0) out vec4 o;
void main() {
    float r = length(uv.xy), a;
    if (uv.z > 1.5) a = 1.0; else if (uv.z > 0.5) a = step(r, 1.0); else a = smoothstep(1.0, 0.3, r);
    a *= c.a; if (a < 0.003) discard;
    vec3 col = c.rgb;
    vec3 d = wp - v.cam.xyz; float f = 1.0 - exp(-length(d) * v.fogc.w);
    col = mix(col, skyColor(normalize(vec3(d.x, max(d.y, 0.0) * 0.3, d.z))), clamp(f, 0.0, 1.0));
    o = vec4(col * a, a);
}
