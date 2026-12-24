#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// paints the level's sky into the small sky texture, once a frame (sunsetSky in common.glsl reads it)
layout(location=0) out vec4 o;
void main() {
    vec3 d = normalize(vec3((gl_FragCoord.xy - SKY_N * 0.5) * SKY_TX, -1.0)), c[2];
    for (int k = 0; k < 2; k++) { starsOn = float(k) * 2.0; c[k] = skyRaw(d); if (k == 0 && v.ext.x < 0.001 && v.ext.w < 5.5) { c[1] = c[0]; break; } }   // without stars, then as if there were one everywhere
    o = vec4(c[0], clamp(dot(c[1] - c[0], vec3(1.0 / 3.0)), 0.0, 2.0));
}
