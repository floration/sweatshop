#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sky_common.glsl"
#include "clouds_common.glsl"
// The clouds on screen, at cloud_res: rgb = light from the clouds (and the haze in front of them), a = the clouds'
// transmittance. Each frame starts its steps at a different offset (interleaved gradient noise + the golden
// ratio sequence); cloud_resolve.frag averages the frames, so the result converges to many more steps.
void main() {
  vec3 d = normalize(viewRay(vUV));
  vec2 px = gl_FragCoord.xy;
  float ign = fract(52.9829189 * fract(dot(px, vec2(0.06711056, 0.00583715))));
  float jit = fract(ign + u.cld5.w);
  float dist;
  vec4 cl = marchClouds(u.camPos.xyz, d, int(u.cld4.x), int(u.cld4.y), jit, false, dist);
  outC = cloudAerial(cl, d, dist);
}
