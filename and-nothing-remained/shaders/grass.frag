#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 col; layout(location=0) out vec4 o;
void main() { float d = length(rel); vec3 c = col*0.95*dayl()*v.day.rgb + col*lamps(rel, vec3(0,1,0))*4.0; o = vec4(mix(c, skyCol(rel/d), fogAmt(rel,1.0)), 1); }
