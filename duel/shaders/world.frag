#version 450
#extension GL_GOOGLE_include_directive : require
// Lit surfaces. uv.x picks the material: 0 plain, 1 tiled panels (uv.y = tile size), 2 emissive, 3 bright skin.
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec2 vUV;
layout(location = 0) out vec4 o;
// the font / icon atlas (vk.h binds the font set for the world pass): material 4 = an icon billboard, its atlas uv
// carried in the normal's xy, solid colour where the icon covers more than half the texel, cut out elsewhere
layout(set = 0, binding = 0) uniform sampler2D font;

#include "fog.glsl"
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

void main() {
  // alpha 0 = keep out of post.frag's dither / posterize / quantize (like player models): goochie's dark gun
  // colours (rocket #9b1a0a) got snapped to black there
  // goochie: a pickup's plate and icon are exactly the gun's HUD colour: alpha 0.75 tells post.frag to skip the
  // colour grade as well (its contrast pushed rocket #ef3a0c to pure red), not just the stylize
  if (vUV.x > 4.5) {  // 5: a weapon pickup's plate, emissive
    o = vec4(applyModelFog(vC.rgb, vP), 0.75);
    return;
  }
  if (vUV.x > 3.5) {  // 4: a weapon pickup's icon billboard
    if (texture(font, vN.xy).r < 0.5) discard;
    o = vec4(applyModelFog(vC.rgb, vP), 0.75);
    return;
  }
  vec3 n = normalize(vN);
  vec3 c = vC.rgb;
  float m = vUV.x;
  vec3 col;
  if (m > 1.5 && m < 2.5) {
    col = c;
  } else {
    vec3 L = normalize(vec3(0.35, 0.25, 0.9));
    float dif = max(dot(n, L), 0.0);
    float hemi = 0.5 + 0.5 * n.z;
    float side = 0.12 * max(dot(n, normalize(vec3(-0.6, 0.8, 0.0))), 0.0);
    col = c * (0.42 + 0.36 * hemi + 0.42 * dif + side);
    if (m > 2.5) col = c * (0.78 + 0.32 * dif);
    if (m > 0.5 && m < 1.5) {
      vec3 an = abs(n);
      vec2 tp = an.z > 0.5 ? vP.xy : (an.x > 0.5 ? vP.yz : vP.xz);
      float ts = vUV.y > 0.0 ? vUV.y : 64.0;
      vec2 g = fract(tp / ts);
      vec2 e = min(g, 1.0 - g) * ts;
      float line = min(e.x, e.y);
      float seam = smoothstep(0.0, 1.6, line);
      float bevel = smoothstep(1.6, 4.0, line);
      vec2 cell = floor(tp / ts);
      float v = hash(cell) * 0.10 - 0.05;
      float fn = hash(floor(tp / 4.0)) * 0.05;
      col *= (0.62 + 0.30 * seam + 0.08 * bevel) * (1.0 + v + fn - 0.025);
      if (an.z < 0.5) col *= 0.70 + 0.30 * smoothstep(0.0, 72.0, vP.z);
    }
    vec3 dl = pc.lpos.xyz - vP;
    float dd = max(length(dl), 1.0);
    float att = clamp(1.0 - dd / max(pc.lpos.w, 1.0), 0.0, 1.0);
    col += c * pc.lcol.rgb * att * att * (0.35 + 0.65 * max(dot(n, dl / dd), 0.0));
  }
  o = vec4(applyModelFog(col, vP), 1.0);
}
