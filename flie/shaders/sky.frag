#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) out vec4 o;
void main() {
    vec2 ndc = gl_FragCoord.xy / v.misc.zw * 2.0 - 1.0;
    vec3 d = normalize(v.camF.xyz + v.camR.xyz * ndc.x * v.camR.w - v.camU.xyz * ndc.y * v.camU.w);
    vec3 c = skyCol(d);
    vec4 cl = cloudRay(d * 60000.0);
    float fogK = 0.0; if (cl.a > 0.0) { float t = abs((CLOUD_Y - v.cam.y) / d.y); fogK = 1.0 - exp(-pow(t / v.fogCol.w, 2.0)); }
    c = mix(c, mix(cl.rgb, c, fogK), cl.a);
    o = vec4(c, 1.0e5);
}
