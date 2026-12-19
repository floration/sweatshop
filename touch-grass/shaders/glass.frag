#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "lighting.glsl"
// A physically based transparent material: the glass pill by the spawn, drawn after the opaque scene over the
// resolved HDR image (a copy of it is what's behind). Ray traced against its exact capsule per pixel:
//   - exact dielectric Fresnel at both surfaces (IOR glass_ior), total internal reflection at the far one
//   - reflection: screen-space reflections, else the IBL (prefiltered for glass_roughness), plus the sun's GGX glint
//   - refraction: Snell's law in, across the body, out; what's behind is found by marching the bent ray through
//     this frame's depth buffer and read from the copy (blurred by the roughness)
//   - absorption: Beer-Lambert over the distance travelled inside (glass_absorption, tinted like green glass)
//   - antialiased edge from the analytic silhouette (no MSAA in this pass)
// Its shadow is in lighting.glsl (glassShadow): the same capsule, the same absorption.
layout(set = 1, binding = 0) uniform sampler2D behind;      // the scene so far
layout(set = 1, binding = 1) uniform sampler2D sceneDepth;  // linear depth
layout(push_constant) uniform PC { vec4 pos; vec4 col; vec4 size; vec4 prev; } pc;
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec3 vLocal;
layout(location = 3) in vec4 vCur;
layout(location = 4) in vec4 vPrev;
layout(location = 0) out vec4 outC;

const vec3 GLASS_TINT = vec3(0.55, 0.85, 0.75);   // transmittance colour per unit absorption (green soda-lime glass)

float fresnelDielectric(float ci, float n1, float n2) {   // unpolarised, exact
  ci = clamp(ci, 0.0, 1.0);
  float st2 = (n1 / n2) * (n1 / n2) * (1.0 - ci * ci);
  if (st2 >= 1.0) return 1.0;
  float ct = sqrt(1.0 - st2);
  float rs = (n1 * ci - n2 * ct) / (n1 * ci + n2 * ct), rp = (n1 * ct - n2 * ci) / (n1 * ct + n2 * ci);
  return 0.5 * (rs * rs + rp * rp);
}
vec2 sceneUV(vec3 Q, out float z) {
  vec4 c = u.viewProj * vec4(Q, 1.0);
  z = c.w;
  return warpNdc(c.xy / max(c.w, 1e-4)) * 0.5 + 0.5;
}
// what the bent ray sees: march it through this frame's depth
vec3 behindAlong(vec3 P, vec3 T, float rough) {
  vec2 hitUV = vec2(-1.0);
  for (int i = 1; i <= 16; i++) {
    float f = float(i) / 16.0, t = 8.0 * f * f;
    float z; vec2 uv = sceneUV(P + T * t, z);
    if (z < 0.05 || uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0) break;
    hitUV = uv;
    if (z > texture(sceneDepth, uv).r) break;
  }
  if (hitUV.x < 0.0) return iblSpecular(T, rough) * u.cld5.z;
  vec2 px = 1.0 / vec2(textureSize(behind, 0));
  float br = rough * 60.0;
  vec3 c = texture(behind, hitUV).rgb * 0.4;
  c += texture(behind, hitUV + vec2(br, 0.0) * px).rgb * 0.15 + texture(behind, hitUV - vec2(br, 0.0) * px).rgb * 0.15;
  c += texture(behind, hitUV + vec2(0.0, br) * px).rgb * 0.15 + texture(behind, hitUV - vec2(0.0, br) * px).rgb * 0.15;
  return c;
}

void main() {
  // the drawn mesh is fatter (size.x, size.y) around the same axis; the glass itself has radius size.w
  float r = pc.size.w, ior = u.mat1.y, rough = max(u.mat1.z, 0.02);
  vec3 cen = pc.pos.xyz + vec3(0.0, pc.size.y * 0.5, 0.0), hc = vec3(0.0, max(pc.size.y * 0.5 - pc.size.x, 0.0), 0.0);
  vec3 pa = cen - hc, pb = cen + hc;
  vec3 ro = u.camPos.xyz, rd = normalize(vPos - ro);
  // the silhouette, antialiased over a pixel
  float dist = length(vPos - ro);
  float pxW = scenePixelAngle() * dist;
  float cov = clamp((r - raySegDist(ro, rd, pa, pb)) / max(pxW, 1e-5) + 0.5, 0.0, 1.0);
  if (cov <= 0.0) discard;
  float t1 = capIntersect(ro, rd, pa, pb, r);
  vec3 P1;
  if (t1 > 0.0) P1 = ro + rd * t1;
  else {   // just outside the true surface (the edge pixels): graze it
    vec3 q = ro + rd * dot(vPos - ro, rd), ba = pb - pa;
    vec3 ax = pa + ba * clamp(dot(q - pa, ba) / dot(ba, ba), 0.0, 1.0);
    P1 = ax + normalize(q - ax) * r;
  }
  // depth test against the opaque scene (this pass has no depth buffer)
  vec2 suv = gl_FragCoord.xy / vec2(textureSize(sceneDepth, 0));
  if (dot(P1 - u.camPos.xyz, u.camFwd.xyz) > texture(sceneDepth, suv).r + 0.01) discard;
  vec3 N1 = capNormal(P1, pa, pb, r);
  vec3 V = -rd;
  float ci = max(dot(V, N1), 0.0);
  float F1 = fresnelDielectric(ci, 1.0, ior);
  // reflection
  vec3 R = reflect(rd, N1);
  vec3 refl = iblSpecular(R, rough) * u.cld5.z;
  vec4 ssr = ssrTrace(P1, N1, R, rough);
  refl = mix(refl, ssr.rgb, ssr.a);
  vec3 L = u.sunDir.xyz;
  float nl = max(dot(N1, L), 0.0);
  vec3 H = normalize(L + V);
  vec3 sunE = u.sunCol.rgb * u.sunDir.w * cloudShadow(P1) * sunShadowMap(P1, N1, nl);
  vec3 glint = D_GGXsun(max(dot(N1, H), 0.0), rough) * V_SmithGGX(ci, nl, rough) * fresnelDielectric(max(dot(H, V), 0.0), 1.0, ior) * nl * sunE;
  // refraction through the body
  vec3 T1 = refract(rd, N1, 1.0 / ior);
  float th = capExit(P1 + T1 * 1e-3, T1, pa, pb, r);
  vec3 P2 = P1 + T1 * th, N2 = capNormal(P2, pa, pb, r);
  float c2 = max(dot(T1, N2), 0.0);
  float F2 = fresnelDielectric(c2, ior, 1.0);
  vec3 T2 = refract(T1, -N2, ior);
  float path = th;
  if (dot(T2, T2) < 1e-4) {   // total internal reflection: bounce once more inside, then out
    vec3 T1b = reflect(T1, N2);
    float th2 = capExit(P2 + T1b * 1e-3, T1b, pa, pb, r);
    P2 += T1b * th2; path += th2;
    N2 = capNormal(P2, pa, pb, r);
    T2 = refract(T1b, -N2, ior);
    if (dot(T2, T2) < 1e-4) T2 = T1b;
    F2 = 0.0;
  }
  vec3 absorb = exp(-u.mat1.w * path * (vec3(1.0) - GLASS_TINT));
  vec3 bg = behindAlong(P2, normalize(T2), rough);
  vec3 c = refl * F1 + bg * (1.0 - F1) * (1.0 - F2) * absorb + glint;
  outC = vec4(atmosphere(c, P1), cov);
}
