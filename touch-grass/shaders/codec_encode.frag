#version 450
#extension GL_GOOGLE_include_directive : enable
#include "codec_common.glsl"
// Stage 11 encoder input: the source in Y'CbCr at codec_bits, chroma subsampled, minus the prediction (see
// codec_common.glsl). inColor = display image, sceneVelocity = motion, sceneHDR slot = last decoded frame.
vec3 source(ivec2 p) { vec3 c = rgbToYcc(texelFetch(inColor, clampP(p), 0).rgb); return vec3(toLevels(c.x), toLevels(c.y), toLevels(c.z)); }
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy), cs = chromaBlock(), bo = (p / cs) * cs;
  vec3 s = source(p);
  if (cs != ivec2(1)) {
    vec2 ch = vec2(0.0);
    for (int j = 0; j < cs.y; j++) for (int i = 0; i < cs.x; i++) ch += source(bo + ivec2(i, j)).yz;
    s.yz = ch / float(cs.x * cs.y);
  }
  outC = vec4(s - predict(p), 0.0);
}
