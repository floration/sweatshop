#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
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
layout(location = 0) out vec4 outC;

float ggx(float nh, float r) {
  float a = r * r, a2 = a * a;
  float d = nh * nh * (a2 - 1.0) + 1.0;
  return a2 / (3.14159 * d * d);
}

void main() {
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
  float rough = clamp(nm.z * u.gD.w, 0.05, 1.0);
  float thick = nm.w;

  vec3 alb = al.rgb * vTint.rgb * u.gE.y;
  float lum = dot(alb, vec3(0.3, 0.59, 0.11));
  alb = max(mix(vec3(lum), alb, u.tr.z), 0.0);
  float ao = vTint.a;

  vec3 L = u.sunDir.xyz;
  vec3 V = normalize(u.camPos.xyz - vPos);
  vec3 sun = u.sunCol.rgb * u.sunDir.w;
  // the lawn shades itself toward the roots: sun reaches the lower blade less
  float selfSh = mix(0.35, 1.0, smoothstep(0.0, 0.85, vH));
  float nl = dot(N, L);
  float diff = max((nl + 0.35) / 1.35, 0.0);
  // light through the blade from behind (back side lit, viewer looking toward the sun)
  float trans = u.gD.x * (1.0 - thick * 0.6) * (max(-nl, 0.0) * 0.6 + 0.6 * pow(max(dot(V, -L), 0.0), 4.0));
  vec3 H = normalize(L + V);
  float spec = ggx(max(dot(N, H), 0.0), rough) * max(nl, 0.0);
  float F = 0.04 + 0.96 * pow(1.0 - max(dot(H, V), 0.0), 5.0);
  vec3 amb = mix(BELOW, ZENITH * 1.3 + HORIZON * 0.3, N.y * 0.5 + 0.5) * u.sunCol.w;
  vec3 c = alb * (sun * (diff + trans * vec3(0.9, 1.0, 0.55)) * selfSh * ao + amb * ao)
         + sun * spec * F * u.gD.y * selfSh * ao;
  c = applyFog(c, vPos);
  outC = vec4(tonemap(c), clamp(a, 0.0, 1.0));
}
