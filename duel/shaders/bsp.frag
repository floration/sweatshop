#version 450
#extension GL_GOOGLE_include_directive : require
// Quake 3 map surfaces. Everything samples one texture array (surface textures, then the lightmaps).
//   vUV  = texture coords      vC.xy = lightmap coords      vC.z = texture layer
//   vC.w = mode * 256 + lightmap layer
// modes: 0 lightmapped, 1 vertex lit (colour rides in vN), 2 fullbright (teleporter wobble, beams),
//        3 sky (two scrolling cloud layers), 4 lightmapped light fixture (adds its own glow)
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(set = 0, binding = 0) uniform sampler2DArray tex;
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec2 vUV;
layout(location = 0) out vec4 o;
#include "fog.glsl"
void main() {
  // z-buffer view (F1 WORLD DEPTH): every map surface, sky included, shows its view depth (the distance along the
  // camera's forward axis) as grey, inverted: black up close rising to white far away, with the contrast pushed
  if (fogDepthView()) {
    vec3 Fw = normalize(vec3(pc.vp[0][3], pc.vp[1][3], pc.vp[2][3]));
    float z = max(dot(vP - pc.cam.xyz, Fw), 0.0);
    float v = 1.0 - exp(-z / 700.0);
    v = clamp((v - 0.45) * 1.6 + 0.45, 0.0, 1.0);
    v = v * v * (3.0 - 2.0 * v);
    o = vec4(applyFog(mix(depthNearCol(), depthFarCol(), v), vP), 1.0);  // recoloured: near colour -> far colour
    return;
  }
  float mode = floor(vC.w / 256.0 + 0.001);
  float lml = vC.w - mode * 256.0;
  float t = pc.cam.w;
  vec3 col;
  if (mode > 2.5 && mode < 3.5) {
    vec3 d = normalize(vP - pc.cam.xyz);
    vec2 st = d.xy / (abs(d.z) + 0.35) * 0.6;
    vec3 a = texture(tex, vec3(st * 2.0 + t * 0.01, vC.z)).rgb;
    vec3 b = texture(tex, vec3(st * 3.0 + t * 0.02, vC.z + 1.0)).rgb;
    col = a + b;
  } else {
    vec2 uv = vUV;
    if (mode > 1.5 && mode < 2.5) uv += 0.03 * sin(uv.yx * 6.2832 + t * 1.3);
    vec3 base = texture(tex, vec3(uv, vC.z)).rgb;
    vec3 light;
    vec3 n = vec3(0.0, 0.0, 1.0);
    if (mode > 0.5 && mode < 1.5) light = vN;
    else if (mode > 1.5 && mode < 2.5) light = vec3(1.0);
    else {
      vec2 lu = clamp(vC.xy, vec2(1.0 / 512.0), vec2(1.0 - 1.0 / 512.0));
      light = texture(tex, vec3(lu, lml)).rgb * 2.8;
      n = normalize(vN);
    }
    col = base * (light + 0.08);
    if (mode > 3.5) col += base * 0.7;
    // rocket / rail flashes
    vec3 dl = pc.lpos.xyz - vP;
    float dd = max(length(dl), 1.0);
    float att = clamp(1.0 - dd / max(pc.lpos.w, 1.0), 0.0, 1.0);
    float lam = (mode > 0.5 && mode < 1.5) ? 0.8 : max(dot(n, dl / dd), 0.0);
    col += base * pc.lcol.rgb * att * att * (0.25 + 0.75 * lam) * 1.6;
  }
  o = vec4(applyFog(col, vP), 1.0);
}
