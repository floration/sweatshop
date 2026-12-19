#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 11: video compression simulation (display-referred in and out) ----------------------------------------
// The codec is a chain of passes: codec_encode, codec_dct_rows, codec_dct_cols, codec_idct_cols, codec_idct_rows,
// codec_decode (+ codec_view for debug, copy for the reference frame); see codec_common.glsl and src/process.h.
// This pass-through is only the stage's placeholder entry in POST_FX; main.cpp runs the chain above instead.
void main() {
  outC = vec4(texture(inColor, vUV).rgb, 1.0);
}
