#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 c; layout(location=2) in vec3 nrm; layout(location=0) out vec4 o;
void main() {
    vec3 n = normalize(nrm); float d = length(rel); vec3 V = rel/d;
    vec3 L = daylight(n, shadow(rel, vec3(0,1,0))) + v.keyCol.rgb*0.15*max(dot(V, v.key.xyz), 0.0);
    o = vec4(mix(c*(L + lights(rel,n)*2.6), air(V), haze(d)), 1);
}
