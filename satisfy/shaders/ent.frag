#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 vRel; layout(location = 1) in vec2 vUv; layout(location = 2) flat in uint vTag; layout(location = 3) in vec4 vCol; layout(location = 4) in vec3 vN;
layout(location = 0) out vec4 o;
void main() {
    vec4 t = texture(tex, vec3(vUv, float(vTag & 0x3ffu))) * vCol; if (t.a < 0.08) discard;
    if ((vTag & 0x8000u) != 0u) { o = vec4(applyFog(t.rgb * 1.6, length(vRel)), t.a); return; }
    vec3 n = normalize(vN); vec3 wp = u.cam.xyz + vRel; bool vm = (vTag & 0x4000u) != 0u; vec3 at = vm ? u.cam.xyz : wp + n * 0.35;
    float fs = 0.62 + 0.38 * n.y * 0.6 + 0.14 * abs(n.x); vec3 L = volumeLight(at) * 1.15 * fs + pointLights(vm ? vec3(0) : vRel, n) + u.amb.rgb * 1.3;
    if (u.sun.w > 0.02 && wp.y > u.win.z - 60.0) L += vec3(0.95, 0.82, 0.62) * max(dot(n, u.sun.xyz), 0.0) * u.sun.w * smoothstep(0.75, 1.0, texture(lightVol, at / 256.0).a);
    o = vec4(applyFog(t.rgb * L, vm ? 0.0 : length(vRel)), t.a);
}
