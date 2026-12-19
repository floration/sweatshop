#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 7 glare, long one-directional spreads of light at 1/4 resolution (src/look.h), each a chain of these
// passes with the tap spacing growing 9x per pass (1, 9, 81 texels), so a few passes reach across the frame:
//   anamorphic streak (horizontal): an anamorphic lens's cylinder elements spread a bright point sideways into a
//     line; weights fall off exponentially with distance
//   CCD smear (vertical): while a CCD shifts its charge down the columns, light keeps falling on it, so a bright
//     source adds the same charge to every pixel of its column: a box over the whole column
// pc.p: tap step in UV (x, y), mode (0 streak, 1 smear), 0
layout(push_constant) uniform PC { vec4 p; } pc;
void main() {
  vec3 acc = vec3(0.0);
  float ws = 0.0;
  for (int i = -4; i <= 4; i++) {
    float w = pc.p.z > 0.5 ? 1.0 : exp(-abs(float(i)) * 0.55);
    vec2 uv = vUV + pc.p.xy * float(i);
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) continue;   // nothing comes from outside the frame
    acc += texture(inColor, uv).rgb * w;
    ws += w;
  }
  outC = vec4(acc / max(ws, 1e-6), 1.0);
}
