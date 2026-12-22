#version 450
// One instance = one shape. The quad is grown to leave room for the contact shadow and soft edge.
layout(location = 0) in vec4 iPos;    // center, half size (virtual units, scale already applied)
layout(location = 1) in vec4 iRot;    // cos, sin, shape, material
layout(location = 2) in vec4 iPar;    // shape parameters
layout(location = 3) in vec4 iFx;     // rim width, softness, seed, extra
layout(location = 4) in vec4 iC0;
layout(location = 5) in vec4 iC1;
layout(location = 6) in vec4 iCo;
layout(push_constant) uniform P { vec4 view; vec4 misc; } pc;  // view: scale x,y offset x,y (to NDC); misc: units per pixel, time
layout(location = 0) out vec2 vP;
layout(location = 1) out vec2 vW;
layout(location = 2) flat out vec4 fHalf;
layout(location = 3) flat out vec4 fPar;
layout(location = 4) flat out vec4 fFx;
layout(location = 5) flat out vec4 fC0;
layout(location = 6) flat out vec4 fC1;
layout(location = 7) flat out vec4 fCo;
layout(location = 8) flat out vec2 fRot;
void main() {
  vec2 q = vec2((gl_VertexIndex & 1) * 2 - 1, (gl_VertexIndex >> 1) * 2 - 1);
  float pad = iFx.x * 3.4 + iFx.y + 1.5 * pc.misc.x;
  vec2 l = q * (iPos.zw + pad);
  vec2 w = iPos.xy + vec2(l.x * iRot.x - l.y * iRot.y, l.x * iRot.y + l.y * iRot.x);
  vP = l; vW = w; fRot = iRot.xy;
  fHalf = vec4(iPos.zw, iRot.zw); fPar = iPar; fFx = iFx; fC0 = iC0; fC1 = iC1; fCo = iCo;
  gl_Position = vec4(w * pc.view.xy + pc.view.zw, 0.0, 1.0);
}
