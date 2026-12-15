#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) out vec4 o;
void main() {
    vec2 uv = gl_FragCoord.xy / v.misc.zw * 2.0 - 1.0;
    vec3 d = normalize(v.camF.xyz + v.camR.xyz * uv.x * v.camR.w - v.camU.xyz * uv.y * v.camU.w);
    o = vec4(skyCol(d, true), 5000.0);
}
