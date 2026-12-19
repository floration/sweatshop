#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 3, screen-space global illumination (at the history's half resolution, after the scene). For each pixel
// of this frame's packed scene (sceneHist: radiance + depth), gi_rays cosine-distributed rays over the normal
// (rebuilt from the depth), each marched gi_steps times through the depth. A ray that hits something brings back
// that surface's light (it's lit, its own GI included: so the bounces add up, one more every frame = multiple
// bounces) and takes away the sky light the scene shaders assumed from that direction. Result: bounce x gi_strength
// - occluded sky x gi_occlusion, the mean radiance over the hemisphere (= irradiance / pi, what diffuse needs).
// Accumulated over frames: reprojected history (inColor), rejected where the depth doesn't match; rays rotate
// every frame. The scene shaders read it next frame (lighting.glsl giAt) and multiply by their albedo.
float histZ(ivec2 p) { return texelFetch(sceneHist, clamp(p, ivec2(0), ivec2(u.ss1.zw) - 1), 0).a; }
vec3 posAt(ivec2 p, float z) { return u.camPos.xyz + sceneRay((vec2(p) + 0.5) / u.ss1.zw * 2.0 - 1.0) * z; }
float ignG(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  float z = histZ(p);
  if (z > 5e4) { outC = vec4(0.0, 0.0, 0.0, 6e4); return; }
  vec3 P = posAt(p, z);
  // normal from the depth: per axis the neighbour on the same surface (the smaller step)
  float zl = histZ(p - ivec2(1, 0)), zr = histZ(p + ivec2(1, 0)), zd = histZ(p - ivec2(0, 1)), zu = histZ(p + ivec2(0, 1));
  vec3 dx = abs(zr - z) < abs(zl - z) ? posAt(p + ivec2(1, 0), zr) - P : P - posAt(p - ivec2(1, 0), zl);
  vec3 dy = abs(zu - z) < abs(zd - z) ? posAt(p + ivec2(0, 1), zu) - P : P - posAt(p - ivec2(0, 1), zd);
  vec3 N = normalize(cross(dy, dx));
  if (dot(N, u.camPos.xyz - P) < 0.0) N = -N;
  vec3 T = normalize(abs(N.y) < 0.99 ? cross(N, vec3(0.0, 1.0, 0.0)) : cross(N, vec3(1.0, 0.0, 0.0))), B = cross(N, T);
  int nr = int(u.gi0.w), ns = int(u.gi1.x);
  float frame = u.camFwd.w;
  float j1 = ignG(gl_FragCoord.xy), j2 = ignG(gl_FragCoord.yx + 41.0);
  vec3 bounce = vec3(0.0), occl = vec3(0.0);
  vec3 P0 = P + N * (0.03 + z * 0.002);
  for (int k = 0; k < 16; k++) {
    if (k >= nr) break;
    float u1 = fract((float(k) + j1) / float(nr) + frame * 0.7548776662);
    float u2 = fract(float(k) * 0.5698402909 + j2 + frame * 0.5698402909);
    float rr = sqrt(u1), ph = 6.2831853 * u2;
    vec3 d = T * (rr * cos(ph)) + B * (rr * sin(ph)) + N * sqrt(max(1.0 - u1, 0.0));
    for (int s = 0; s < 32; s++) {
      if (s >= ns) break;
      float f = (float(s) + j1) / float(ns);
      float t = u.gi1.y * f * f + 0.04;
      vec4 c = u.viewProj * vec4(P0 + d * t, 1.0);
      if (c.w < 0.05) break;
      vec2 uv = warpNdc(c.xy / c.w) * 0.5 + 0.5;
      if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0) break;
      float dz = c.w - histZ(ivec2(uv * u.ss1.zw));
      if (dz > 0.02 + c.w * 0.003 && dz < u.gi1.w) {
        bounce += min(texture(sceneHist, uv).rgb, vec3(40.0));
        occl += (u.cld5.y > 0.5 ? iblSpecular(d, 0.75) : skyColor(d)) * u.sky0.w;
        break;
      }
    }
  }
  vec3 delta = (bounce * u.gi0.y - occl * u.gi0.z) / float(max(nr, 1));
  // temporal accumulation (the previous result, reprojected; the dummy texture when there's none: depth 0 rejects)
  vec4 pc = u.prevViewProj * vec4(P, 1.0);
  float w = 0.0;
  vec3 prev = vec3(0.0);
  if (pc.w > 0.05) {
    vec2 uvp = warpNdc(pc.xy / pc.w) * 0.5 + 0.5;
    if (uvp.x > 0.0 && uvp.y > 0.0 && uvp.x < 1.0 && uvp.y < 1.0) {
      vec4 h = texture(inColor, uvp);
      if (abs(h.a - pc.w) < 0.05 * pc.w + 0.05) { w = u.gi1.z; prev = h.rgb; }
    }
  }
  outC = vec4(mix(delta, prev, w), z);
}
