#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "lighting.glsl"
layout(set = 0, binding = 1) uniform sampler2DArray texAlbedo;   // sRGB colour + alpha
layout(set = 0, binding = 2) uniform sampler2DArray texNrm;      // normal xy, roughness, thickness

layout(location = 0) in vec2 vUV;
layout(location = 1) in vec3 vPos;
layout(location = 2) in vec3 vN;
layout(location = 3) in vec3 vT;
layout(location = 4) in vec3 vB;
layout(location = 5) in vec4 vTint;
layout(location = 6) flat in float vLayer;
layout(location = 7) in float vH;
layout(location = 8) in vec4 vCur;
layout(location = 9) in vec4 vPrev;
#ifdef SHADOW_PASS
// The sun shadow map (grass_shadow.frag.inc): depth only, the blade's cut-out shape from its alpha.
void main() {
  if (texture(texAlbedo, vec3(vUV, vLayer)).a < 0.5) discard;
}
#else
layout(location = 0) out vec4 outC;      // HDR radiance, alpha = coverage
layout(location = 1) out vec2 outVel;    // motion vector

void main() {
  // ---- Stage 1: geometry & material
  vec3 tc = vec3(vUV, vLayer);
  vec4 al = texture(texAlbedo, tc);
  // alpha to coverage, sharpened so blade edges stay crisp at any mip
  float a = (al.a - 0.5) / max(fwidth(al.a), 1e-4) + 0.5;
  if (a <= 0.0) discard;
  vec4 nm = texture(texNrm, tc);
  vec3 tn;
  tn.xy = (nm.xy * 2.0 - 1.0) * u.gD.z;
  tn.z = sqrt(max(1.0 - dot(tn.xy, tn.xy), 0.0));
  vec3 N = normalize(normalize(vT) * tn.x + normalize(vB) * tn.y + normalize(vN) * tn.z);
  if (!gl_FrontFacing) N = -N;

  vec3 alb = al.rgb * vTint.rgb * u.gE.y;
  float lum = dot(alb, vec3(0.3, 0.59, 0.11));
  alb = max(mix(vec3(lum), alb, u.tr.z), 0.0);

  Surface s = surfaceDefault(alb, N);
  s.rough = clamp(nm.z * u.gD.w, 0.05, 1.0);
  s.ao = vTint.a;
  // the lawn shades itself toward the roots (finer than the shadow map sees); without the map, the pills'
  // fake contact shadows stand in for real ones
  s.shadow = mix(0.35, 1.0, smoothstep(0.0, 0.85, vH)) * (u.shd0.x > 0.5 ? 1.0 : vTint.a);
  s.wrap = 0.35;
  s.trans = u.gD.x * (1.0 - nm.w * 0.6);                              // thinner edges let more light through
  s.transTint = vec3(0.9, 1.0, 0.55);
  s.spec = u.gD.y;
  s.contactK = u.shd2.w;

  // ---- Stages 2-4
  outC = vec4(shadeScene(s, vPos), clamp(a, 0.0, 1.0));
  outVel = motionVector(vCur, vPrev);
}
#endif
