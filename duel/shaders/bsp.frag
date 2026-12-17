#version 450
#extension GL_GOOGLE_include_directive : require
// Quake 3 map surfaces. Everything samples one texture array (surface textures, then the lightmaps).
//   vUV  = texture coords      vC.xy = lightmap coords      vC.z = texture layer
//   vC.w = mode * 256 + lightmap layer
// modes: 0 lightmapped, 1 vertex lit (colour rides in vN), 2 fullbright (teleporter wobble, beams),
//        3 sky (two scrolling cloud layers), 4 lightmapped light fixture (adds its own glow),
//        5 flat colour (untextured, vN = colour * light)
//        6 flat colour x ambient occlusion lightmap (vN = colour, vC.xy = AO lightmap coords, vC.z = AO strength)
//        7 concrete (layer 0) x ambient occlusion lightmap (as 6)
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
    o = vec4(applyFog(depthColour(vP), vP), 1.0);  // recoloured: near colour -> far colour (fog.glsl)
    return;
  }
  float mode = floor(vC.w / 256.0 + 0.001);
  float lml = vC.w - mode * 256.0;
  float t = pc.cam.w;
  vec3 col;
  if (mode > 5.5) {
    // soft baked ambient occlusion: sampled at the top mip only (smooth already, and no bleeding between charts)
    float ao = textureLod(tex, vec3(vC.xy, lml), 0.0).r;
    float k = 1.0 - vC.z * (1.0 - ao);
    vec3 base = mode > 6.5 ? texture(tex, vec3(vUV, 0.0)).rgb : vN;
    col = base * k;
    vec3 dl = pc.lpos.xyz - vP;
    float dd = max(length(dl), 1.0);
    float att = clamp(1.0 - dd / max(pc.lpos.w, 1.0), 0.0, 1.0);
    col += base * pc.lcol.rgb * att * att * 1.6;
  } else if (mode > 2.5 && mode < 3.5) {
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
    bool flatCol = mode > 4.5 && mode < 5.5;  // flat colour: no texture, the vertex carries colour * light
    if (flatCol) { base = vec3(1.0); light = vN; mode = 1.0; }
    else if (mode > 0.5 && mode < 1.5) light = vN;
    else if (mode > 1.5 && mode < 2.5) light = vec3(1.0);
    else {
      vec2 lu = clamp(vC.xy, vec2(1.0 / 512.0), vec2(1.0 - 1.0 / 512.0));
      light = texture(tex, vec3(lu, lml)).rgb * 2.8;
      n = normalize(vN);
    }
    col = flatCol ? light : (mode > 0.5 && mode < 1.5) ? base * light : base * (light + 0.08);  // the map is unlit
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
