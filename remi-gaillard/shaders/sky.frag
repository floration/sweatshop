#version 450
#include "common.glsl"
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 o;

void main() {
    vec3 d = normalize(U.camF.xyz + U.camR.xyz * (vNdc.x * U.camR.w) - U.camU.xyz * (vNdc.y * U.camU.w));
    vec3 c = mix(U.skyHor.rgb, U.skyTop.rgb, pow(clamp(d.y, 0.0, 1.0), 0.55));
    float s = max(dot(d, U.sun.xyz), 0.0);
    c += U.sunCol.rgb * pow(s, 16.0) * 0.12;
    if (s > 0.9985) c = vec3(1.0, 0.97, 0.86);
    c = mix(U.fogCol.rgb, c, smoothstep(-0.10, 0.05, d.y));
    c = mix(c, vec3(0.27, 0.38, 0.18), smoothstep(-0.015, -0.04, d.y));      // below the horizon there is only earth: snapped seams in the ground must not sparkle
    o = vec4(crush(c, gl_FragCoord.xy), 1.0);
}
