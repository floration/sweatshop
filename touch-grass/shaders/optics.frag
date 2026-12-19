#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 7: optics (HDR in, HDR out) ---------------------------------------------------------------------------
// Depth of field, step 3 (full resolution): the sharp image where it's in focus, the low-res blurred one
// (dof_coc + dof_blur.frag) where this pixel or a blurred foreground over it is out of focus. The focus distance
// comes from the camera's AF (src/camera.h); the blur size from focal length, aperture and sensor width.
//   inColor = sharp image, sceneDepth = depth (lens-warped), sceneHDR slot = the blurred image
// Planned here too: longitudinal CA, coma, astigmatism, spherical aberration, purple fringing.
void main() {
  vec3 sharp = texture(inColor, vUV).rgb;
  vec4 b = texture(sceneHDR, vUV);
  float c = cocAtUV(vUV, depthAt(vUV));
  float t = smoothstep(0.6, 1.8, max(abs(c), b.a));
  vec3 col = mix(sharp, b.rgb, t);
  if (int(u.cam1.w + 0.5) == 2) {   // debug: blur circle, orange = in front of focus, blue = behind, grey = sharp
    float g = luma(sharp) * 0.35;
    vec3 tint = c > 0.0 ? vec3(1.0, 0.45, 0.1) : vec3(0.15, 0.4, 1.0);
    float k = clamp(abs(c) / 8.0, 0.0, 1.0);
    col = mix(vec3(g), tint * (0.25 + 0.75 * k), smoothstep(0.3, 1.0, abs(c)));
    if (abs(c) < 0.5) col = mix(col, vec3(0.2, 0.9, 0.3), 0.35);   // inside the depth of field
  }
  outC = vec4(col, 1.0);
}
