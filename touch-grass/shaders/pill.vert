#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// A capsule built from gl_VertexIndex: NU around, NV+1 bands from top pole to bottom pole, the middle band is the
// straight cylinder part. 6 vertices per quad.
// pos: feet xyz, yaw; col: rgb, material (1 player, 2 gold, 3 jade, 4 glass); size: radius, height, 1 = shadow map;
// prev: last frame's pos
layout(push_constant) uniform PC { vec4 pos; vec4 col; vec4 size; vec4 prev; } pc;
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec3 vN;
layout(location = 2) out vec3 vLocal;
layout(location = 3) out vec4 vCur;
layout(location = 4) out vec4 vPrev;
const int NU = 32, NV = 16;
vec3 place(vec3 lp, vec4 feetYaw) {   // local +z faces the yaw direction
  float cy = cos(feetYaw.w), sy = sin(feetYaw.w);
  vec2 rz = mat2(cy, -sy, sy, cy) * lp.xz;
  return feetYaw.xyz + vec3(rz.x, lp.y + pc.size.y * 0.5, rz.y);
}
void main() {
  int q = gl_VertexIndex / 6, c = gl_VertexIndex % 6;
  int iu = q % NU, iv = q / NU;
  const ivec2 corner[6] = ivec2[](ivec2(0, 0), ivec2(1, 0), ivec2(1, 1), ivec2(0, 0), ivec2(1, 1), ivec2(0, 1));
  int bu = iu + corner[c].x, bk = iv + corner[c].y;
  float r = pc.size.x, hc = max(pc.size.y * 0.5 - r, 0.0);
  float th, yo;
  if (bk <= NV / 2) { th = float(bk) / float(NV) * 3.14159265; yo = hc; }
  else { th = float(bk - 1) / float(NV) * 3.14159265; yo = -hc; }
  float ph = float(bu) / float(NU) * 6.2831853;
  vec3 n = vec3(sin(th) * cos(ph), cos(th), sin(th) * sin(ph));
  vec3 lp = n * r + vec3(0.0, yo, 0.0);
  vec3 wp = place(lp, pc.pos);
  float cy = cos(pc.pos.w), sy = sin(pc.pos.w);
  vec2 nz = mat2(cy, -sy, sy, cy) * n.xz;
  vLocal = lp;
  vN = vec3(nz.x, n.y, nz.y);
  vPos = wp;
  vCur = u.viewProj * vec4(wp, 1.0);
  gl_Position = pc.size.z > 0.5 ? u.shadowVP * vec4(wp, 1.0) : jitterClip(sceneClip(wp, vCur));
  vPrev = u.prevViewProj * vec4(place(lp, pc.prev), 1.0);
}
