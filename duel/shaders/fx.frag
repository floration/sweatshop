#version 450
#extension GL_GOOGLE_include_directive : require
// Additive glow: falls off from the quad's middle (uv 0.5,0.5). Beams use u = 0.5 so they only fade across their width.
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec2 vUV;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 0) uniform sampler2DArray tex;  // the skin texture array (vk.h binds it for the fx pass)
#include "fog.glsl"
void main() {
  if (vC.a <= -9.0) {
    // a player's blob shadow (game.h playerShadow), marked a = -10 - darkness: a dark disc with a soft rim. Premultiplied blend
    // (vk.h): colour 0, alpha = coverage, so it darkens the floor under it. Never faded (not even by fog).
    float r = length(vUV * 2.0 - 1.0);
    float cov = 1.0 - smoothstep(0.75, 1.0, r);
    o = vec4(0.0, 0.0, 0.0, clamp(-vC.a - 10.0, 0.0, 1.0) * cov);
    return;
  }
  if (vC.a <= -5.0) {
    // blood splat (game.h PT_BLOOD / PT_BLOODS), marked a = -6 - dissolve: one of goochie's ink stain blobs from the
    // atlas in layer 3 of the skin texture array (uv = atlas uv), drawn solid (premultiplied, covers what's behind).
    // r = shade, g = seed, b = screen block size in px (0 = no block dissolve). The splash drops burn away in whole
    // screen-pixel blocks with a hot edge, the same as the gibs (skin.frag).
    // b < 0: a drop's trail (a tapered ribbon), solid in the splats' own red, no texture
    vec4 t = vC.b < -0.5 ? vec4(0.92, 0.05, 0.09, 1.0) : texture(tex, vec3(vUV, 3.0));
    float cov = smoothstep(0.3, 0.6, t.a);
    if (cov <= 0.0) discard;
    float dis = clamp(-vC.a - 6.0, 0.0, 1.0);
    vec3 col = t.rgb * vC.r * 1.5;
    if (vC.b >= 1.0 && dis > 0.0) {
      vec2 cell = floor(gl_FragCoord.xy / floor(vC.b));
      float h = fract(sin(dot(cell + vC.g * 97.0, vec2(12.9898, 78.233))) * 43758.5453);
      if (h < dis) discard;
      if (h < dis + 0.15 * min(dis * 8.0, 1.0)) col = mix(col, vec3(1.0, 0.45, 0.25), 0.8);
    }
    // solid ink, so it fogs like a model (into the fog colour), not like a glow (to nothing)
    col = applyModelFog(col, vP);
    o = vec4(col * cov, cov);
    return;
  }
  float d = length(vUV * 2.0 - 1.0);
  float f = clamp(1.0 - d, 0.0, 1.0);
  f = f * f * (3.0 - 2.0 * f);
  // the distance fog dims glows too (same squared falloff as fog.glsl), and so does the z-buffer view's ramp
  float k = pc.misc.x * length(vP - pc.cam.xyz);
  float vis = exp(-k * k);
  if (fogDepthView()) vis *= 1.0 - depthRamp(vP);
  o = vec4(vC.rgb * vC.a * f * vis, 0.0);
}
