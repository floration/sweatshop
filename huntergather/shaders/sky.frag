#version 450
#include "common.glsl"
layout(location = 0) in vec2 q; layout(location = 0) out vec4 o;
void main() {
    if (u.camF.w > 0.5) { o = vec4(mix(vec3(0.16, 0.23, 0.26), vec3(0.09, 0.13, 0.16), smoothstep(-1.0, 1.0, length(q) - 0.6)), 1); return; }
    vec3 d = normalize(u.camF.xyz + u.camR.xyz * q.x * u.camR.w - u.camU.xyz * q.y * u.camU.w); float e = asin(clamp(d.y, -1.0, 1.0)) * 57.2958;
    vec3 c = mix(vec3(0.769, 0.922, 0.969), vec3(0.247, 0.576, 0.867), smoothstep(-1.0, 32.0, e)); float x = atan(d.x, -d.z) / 6.2831853 + u.cam.w * 0.00035; vec2 g = vec2(fract(x), clamp(1.0 - e / 46.0, 0.0, 1.0)); vec2 t = textureLod(skyTex, g, 0.0).rg; float m = t.r * step(0.0, e) * smoothstep(46.0, 38.0, e); c = mix(c, mix(vec3(0.706, 0.812, 0.902), vec3(1), smoothstep(0.35, 0.8, t.g)), m * 0.96); o = vec4(c, 1);
}
