#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec4 inP;   // x, y (pixels), u, v
layout(location = 1) in vec4 inC;
layout(location = 0) out vec2 vUV;
layout(location = 1) out vec4 vC;
void main() {
  vUV = inP.zw;
  vC = vec4(pow(inC.rgb, vec3(2.2)), inC.a);   // the target is sRGB: hand it linear colour
  gl_Position = vec4(inP.x / u.fogP.y * 2.0 - 1.0, inP.y / u.fogP.z * 2.0 - 1.0, 0.0, 1.0);
}
