#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// IBL step 2: one prefiltered level (128x64 equirect). inColor = the level before. Push constant x = the
// roughness added on top of it (GGX lobes of roughness a and b chain to about sqrt(a^2 + b^2)), y = 1 for
// irradiance (cosine-weighted, E / pi) instead. Importance sampled with a fixed Hammersley set (N = V = R, the
// usual split-sum assumption), so the result is the same every frame for the same sky.
layout(push_constant) uniform PC { vec4 p; } pc;
vec2 eqUV(vec3 d) { return vec2(atan(d.x, d.z) * (0.5 / 3.14159265) + 0.5, acos(clamp(d.y, -1.0, 1.0)) / 3.14159265); }
vec2 hammersley(uint i, uint n) {
  uint b = i;
  b = (b << 16u) | (b >> 16u); b = ((b & 0x55555555u) << 1u) | ((b & 0xAAAAAAAAu) >> 1u);
  b = ((b & 0x33333333u) << 2u) | ((b & 0xCCCCCCCCu) >> 2u); b = ((b & 0x0F0F0F0Fu) << 4u) | ((b & 0xF0F0F0F0u) >> 4u);
  b = ((b & 0x00FF00FFu) << 8u) | ((b & 0xFF00FF00u) >> 8u);
  return vec2(float(i) / float(n), float(b) * 2.3283064365386963e-10);
}
void main() {
  float az = (vUV.x - 0.5) * 6.2831853, zen = vUV.y * 3.14159265;
  vec3 N = vec3(sin(zen) * sin(az), cos(zen), sin(zen) * cos(az));
  vec3 up = abs(N.y) < 0.999 ? vec3(0, 1, 0) : vec3(1, 0, 0);
  vec3 tx = normalize(cross(up, N)), ty = cross(N, tx);
  const uint NS = 48u;
  vec3 acc = vec3(0.0); float w = 0.0;
  bool irr = pc.p.y > 0.5;
  float a = pc.p.x * pc.p.x, a2 = a * a;
  for (uint i = 0u; i < NS; i++) {
    vec2 xi = hammersley(i, NS);
    float ph = 6.2831853 * xi.x, ct, st;
    if (irr) { ct = sqrt(1.0 - xi.y); }                            // cosine-weighted hemisphere
    else ct = sqrt((1.0 - xi.y) / (1.0 + (a2 - 1.0) * xi.y));    // GGX half vector
    st = sqrt(max(1.0 - ct * ct, 0.0));
    vec3 h = tx * (st * cos(ph)) + ty * (st * sin(ph)) + N * ct;
    vec3 L = irr ? h : reflect(-N, h);
    float nl = dot(N, L);
    if (nl <= 0.0) continue;
    float wi = irr ? 1.0 : nl;
    acc += texture(inColor, eqUV(L)).rgb * wi; w += wi;
  }
  outC = vec4(acc / max(w, 1e-4), 1.0);
}
