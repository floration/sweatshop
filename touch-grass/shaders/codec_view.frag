#version 450
#extension GL_GOOGLE_include_directive : enable
#include "codec_common.glsl"
// Stage 11 debug views (codec_debug), on top of the decoded picture (inColor); sceneHDR slot = the decoded
// Y'CbCr frame (alpha = the luma residual the frame had to encode).
//   1 block grid: 8x8 transform blocks, 16x16 macroblocks; green = keyframe, blue -> red = P frame quantiser
//   2 prediction error: bright where the motion-compensated prediction failed (what costs bits)
//   3 chroma only (luma set to mid grey), shows the subsampling
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  vec3 rgb = texelFetch(inColor, p, 0).rgb;
  vec4 d = texelFetch(sceneHDR, p, 0);
  int dbg = int(u.cod1.z + 0.5);
  if (dbg == 1) {
    vec3 tint = u.cod0.z > 0.5 ? vec3(0.3, 1.0, 0.3) : mix(vec3(0.3, 0.6, 1.0), vec3(1.0, 0.2, 0.2), clamp(u.cod0.x / 4.0, 0.0, 1.0));
    if ((p.x & 7) == 0 || (p.y & 7) == 0) rgb = mix(rgb, tint, 0.45);
    if ((p.x & 15) == 0 || (p.y & 15) == 0) rgb = mix(rgb, tint, 0.35);
  } else if (dbg == 2) rgb = vec3(1.0, 0.8, 0.5) * pow(clamp(d.w / 64.0, 0.0, 1.0), 2.2);
  else if (dbg == 3) {
    ivec2 cs = chromaBlock(), b = (p / cs) * cs + cs / 2;
    rgb = yccToRgb(vec3(128.0, texelFetch(sceneHDR, clampP(b), 0).yz));
  }
  outC = vec4(rgb, 1.0);
}
