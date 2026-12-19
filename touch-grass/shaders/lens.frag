#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 6: camera lens simulation (HDR in, HDR out) -----------------------------------------------------------
// Placeholder: passes the image through.
// Planned: depth of field from sceneDepth (aperture, focus distance, bokeh shape), bloom / veiling glare,
// lens flares and ghosts from bright sources, natural vignetting (cos^4), focal length / FOV coupling.
void main() {
  outC = vec4(texture(inColor, vUV).rgb, 1.0);
}
