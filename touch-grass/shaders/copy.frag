#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// A plain copy (stage 11 keeps its decoded frame for the next frame's prediction).
void main() { outC = vec4(texelFetch(inColor, ivec2(gl_FragCoord.xy), 0).rgb, 1.0); }
