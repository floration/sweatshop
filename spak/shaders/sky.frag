#version 450
#extension GL_GOOGLE_include_directive : enable
// The backdrop: the UniverseBox bakes (day and night, crossfaded along the orbit) plus the sun, which is drawn here
// rather than baked so it can travel across the sky and set behind the planet.
#include "common.glsl"
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 outC;
void main() {
    vec3 d = normalize(g.camF.xyz + g.camR.xyz * (vNdc.x * g.camR.w) - g.camU.xyz * (vNdc.y * g.camU.w));
    vec3 c = skyAt(d, 0.0);
    float below = smoothstep(-g.misc.x + 0.004, -g.misc.x - 0.004, d.y);   // the planet hides what is behind it
    float cs = max(dot(d, g.sun.xyz), 0.0);
    float disk = smoothstep(0.99985, 0.99992, cs);
    float glow = pow(cs, 900.0) * 2.5 + pow(cs, 90.0) * 0.25 + pow(cs, 12.0) * 0.03;
    c += g.sunCol.rgb * (disk * 60.0 + glow) * g.misc2.x * (1.0 - below);
    outC = vec4(c, 1.0);
}
