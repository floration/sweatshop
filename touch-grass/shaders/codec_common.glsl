// Stage 11: a block-transform video codec, encoder and decoder, as a chain of passes (src/process.h, main.cpp):
//   codec_encode    display RGB -> gamma -> Y'CbCr (BT.709, 0..255, rounded to codec_bits), chroma averaged over
//                   its subsampling block, minus the prediction: mid grey for a keyframe (I frame), else the last
//                   decoded frame moved by one motion vector per 16x16 macroblock (P frame)
//   codec_dct_rows  8-point DCT-II along rows (orthonormal: the same scale as JPEG's coefficients)
//   codec_dct_cols  ... along columns, then quantised with the JPEG luma / chroma tables x the rate control's scale
//                   (P frames round toward zero a little more, as encoders do: detail that doesn't fit is dropped)
//   codec_idct_cols / codec_idct_rows  back, plus the prediction again = the decoded frame
//   codec_decode    chroma upsampled (bilinear between chroma sample centres), deblocking, Y'CbCr -> RGB
// Blocking, ringing, mosquito noise, chroma bleeding, banding, smearing of moving content until the next keyframe
// and bitrate starvation on fast motion all follow from that.
#include "post_common.glsl"
#define history sceneHDR

const float QL[64] = float[64](16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56,
  14, 17, 22, 29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92,
  49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99);
const float QC[64] = float[64](17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99,
  47, 66, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
  99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99);

ivec2 chromaBlock() {
  int m = int(u.cod0.y + 0.5);
  return m == 0 ? ivec2(1, 1) : m == 1 ? ivec2(2, 1) : m == 2 ? ivec2(2, 2) : ivec2(4, 1);
}
float codecLevels() { return exp2(u.cod0.w) - 1.0; }
float toLevels(float v255) { float L = codecLevels(); return floor(v255 / 255.0 * L + 0.5) / L * 255.0; }
vec3 rgbToYcc(vec3 lin) {   // display linear -> Y'CbCr 0..255 (Cb, Cr centred on 128)
  vec3 g = pow(clamp(lin, 0.0, 1.0), vec3(1.0 / 2.2));
  float y = dot(g, vec3(0.2126, 0.7152, 0.0722));
  return vec3(y, (g.b - y) / 1.8556 + 0.5, (g.r - y) / 1.5748 + 0.5) * 255.0;
}
vec3 yccToRgb(vec3 ycc) {
  vec3 v = ycc / 255.0;
  float y = v.x, cb = v.y - 0.5, cr = v.z - 0.5;
  vec3 g = vec3(y + 1.5748 * cr, y - 0.1873 * cb - 0.4681 * cr, y + 1.8556 * cb);
  return pow(clamp(g, 0.0, 1.0), vec3(2.2));
}
ivec2 texSize() { return textureSize(inColor, 0); }
ivec2 clampP(ivec2 p) { return clamp(p, ivec2(0), texSize() - 1); }

// The prediction for pixel p: mid grey (I frame) or the previous decoded frame through this macroblock's motion
vec3 predictPixel(ivec2 p) {
  if (u.cod0.z > 0.5 || u.cod1.x < 0.5) return vec3(128.0);
  vec2 size = vec2(texSize());
  vec2 mbc = (vec2(p / 16) * 16.0 + 8.0) / size;            // macroblock centre
  vec2 mv = texture(sceneVelocity, mbc).rg;
  return rgbToYcc(texture(history, (vec2(p) + 0.5) / size - mv).rgb);
}
// luma at the pixel, chroma averaged over the pixel's chroma block (the encoder's subsampling)
vec3 predict(ivec2 p) {
  ivec2 cs = chromaBlock(), bo = (p / cs) * cs;
  vec3 c = predictPixel(p);
  if (cs == ivec2(1)) return c;
  vec2 ch = vec2(0.0);
  for (int j = 0; j < cs.y; j++) for (int i = 0; i < cs.x; i++) ch += predictPixel(clampP(bo + ivec2(i, j))).yz;
  return vec3(c.x, ch / float(cs.x * cs.y));
}
float dctC(int k) { return k == 0 ? 0.35355339 : 0.5; }
float dctCos(int n, int k) { return cos(float((2 * n + 1) * k) * 0.19634954); }   // pi / 16
