#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sensor_common.glsl"
// ---- Stage 8: sensor simulation (HDR in, HDR out) ----------------------------------------------------------------
// One fragment = one photosite (the target is sensor_res x the screen). With the Bayer filter on, each photosite
// records only its own colour into an R32F mosaic, and demosaic.frag rebuilds RGB; with it off, every photosite
// records all three channels independently (like a 3-chip camera) straight into RGBA16F.
// Later: rolling shutter and motion blur from the velocity buffer, blooming past the full well.
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  vec3 s = texture(inColor, vUV).rgb;   // the image the lens formed, over this photosite
  if (u.sens3.x > 0.5) {
    int c = bayerChannel(p);
    outC = vec4(photosite(s[c], c, p), 0.0, 0.0, 0.0);
  } else {
    outC = vec4(photosite(s.r, 0, p), photosite(s.g, 1, p), photosite(s.b, 2, p), 1.0);
  }
}
