#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sensor_common.glsl"
// Stage 8 debug views (sensor_debug). Runs right after the sensor, so later stages tone-map it like the picture.
//   inColor   = what the sensor recorded (demosaiced), at sensor resolution
//   sceneDepth slot = the raw R32F mosaic (dummy without the Bayer filter)
//   sceneHDR slot   = the clean image that reached the sensor
#define rawMosaic sceneDepth
#define cleanImage sceneHDR
vec3 heat(float t) { return clamp(vec3(t * 3.0, t * 3.0 - 1.0, t * 3.0 - 2.0), 0.0, 1.0); }

void main() {
  int mode = int(u.sens3.z + 0.5);
  float gain = u.sens3.w;
  ivec2 size = textureSize(inColor, 0);
  ivec2 p = clamp(ivec2(vUV * vec2(size)), ivec2(0), size - 1);   // the photosite under this pixel
  vec3 rec = texture(inColor, vUV).rgb, clean = texture(cleanImage, vUV).rgb;
  vec3 col;
  if (mode == 1) {   // the raw mosaic, each photosite in its filter colour
    if (u.sens3.x > 0.5) {
      int c = bayerChannel(p);
      vec3 m = c == 0 ? vec3(1, 0, 0) : c == 1 ? vec3(0, 1, 0) : vec3(0, 0, 1);
      col = m * texelFetch(rawMosaic, p, 0).r;
    } else col = rec;
  } else if (mode == 2) {   // the noise alone, amplified around mid grey
    col = vec3(0.18) + (rec - clean) * gain;
  } else if (mode == 3) {   // expected SNR of the green photosites: black 0 dB, red 10, yellow 20, white 40 dB
    float db = 20.0 * log(max(photositeSNR(clean.g, 1), 1e-4)) / log(10.0);
    col = heat(db / 40.0);
    float ct = abs(fract(db / 10.0 + 0.5) - 0.5) / max(fwidth(db / 10.0), 1e-5);
    col = mix(vec3(0.0, 0.6, 1.0), col, clamp(ct, 0.0, 1.0));   // blue contour every 10 dB
  } else if (mode == 4) {   // the fixed pattern alone: PRNU on mid grey + offsets + dark/hot signal
    int c = u.sens3.x > 0.5 ? bayerChannel(p) : 1;
    SiteFixed f = siteFixed(p, c);
    float K = u.sens0.x * SENSOR_QE[c];
    float v = 0.18 * (f.gain - 1.0) + (f.offsetE + f.darkE - u.sens1.z) / K;
    col = vec3(0.18 + v * gain);
  } else {   // hot pixels: where they are and how bright they come out at these settings
    float h = 0.0;
    for (int c = 0; c < 3; c++) {
      SiteFixed f = siteFixed(p, c);
      if (f.hot) h = max(h, (f.darkE - u.sens1.z) / (u.sens0.x * SENSOR_QE[c]));
    }
    col = h > 0.0 ? heat(0.35 + clamp(log2(1.0 + h * 50.0) / 8.0, 0.0, 0.65)) : rec * 0.15;
  }
  outC = vec4(col, 1.0);
}
