#version 450
#extension GL_GOOGLE_include_directive : require
// Additive glow: falls off from the quad's middle (uv 0.5,0.5). Beams use u = 0.5 so they only fade across their width.
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec2 vUV;
layout(location = 0) out vec4 o;
#include "fog.glsl"
void main() {
  if (vC.a <= -9.0) {
    // a player's blob shadow (game.h playerShadow), marked a = -10 - darkness: a dark disc with a soft rim. Premultiplied blend
    // (vk.h): colour 0, alpha = coverage, so it darkens the floor under it. Fog thins it out with distance.
    float r = length(vUV * 2.0 - 1.0);
    float cov = 1.0 - smoothstep(0.75, 1.0, r);
    float k = pc.misc.x * length(vP - pc.cam.xyz);
    o = vec4(0.0, 0.0, 0.0, clamp(-vC.a - 10.0, 0.0, 1.0) * cov * exp(-k * k));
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
