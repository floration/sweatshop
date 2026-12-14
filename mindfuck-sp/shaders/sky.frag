#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec2 ndc; layout(location=0) out vec4 o;
void main() {
    vec3 d = normalize(v.camF.xyz + v.camR.xyz*ndc.x*v.camR.w - v.camU.xyz*ndc.y*v.camU.w);
    vec3 c = skyCol(d);
    if (!under() && v.misc.y > 0.5) {   // the night after: a low red smear where the sun should not be
        float s = pow(max(0.0, dot(d, normalize(vec3(0.6, 0.06, 0.8)))), 18.0);
        c += vec3(0.5, 0.05, 0.03)*s*0.8;
    }
    o = vec4(c, 1);
}
