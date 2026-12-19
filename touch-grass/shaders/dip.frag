#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "tonemap.glsl"
// ---- Stage 10: digital image processing (scene-referred HDR in, display-referred out) -----------------------------
// In the order light and the camera's processor see it:
//   bloom      the summed mip chain (sceneHDR slot), mixed in by energy: mix(image, bloom, strength), so it moves
//              light around instead of adding it
//   halation   light that went through the sensor stack, bounced off the back and came back as a red/orange halo
//              (long wavelengths go deepest). Only from highlights above halation_threshold, with a small radius
//              (the 1/4 res bloom level, sceneVelocity slot)
//   tone curve with highlight rolloff (tonemap.glsl: GT7 by default)
// Sharpening follows in sharpen.frag (it needs neighbouring pixels of this result).
// Debug (dip_debug): 1 bloom only, 2 halation only, 3 a plot of the tone curve, 4 is in sharpen.frag.
#define bloomTex sceneHDR
#define halationTex sceneVelocity

vec3 curvePlot(vec3 col) {   // bottom-left box: scene stops -8..+6 around mid grey (x) against display (y, gamma)
  vec2 px = gl_FragCoord.xy, size = vec2(360.0, 200.0) * (u.cam3.y / 1080.0);
  vec2 o = vec2(20.0, u.cam3.y - 20.0 - size.y);
  vec2 q = (px - o) / size;
  if (q.x < 0.0 || q.y < 0.0 || q.x > 1.0 || q.y > 1.0) return col;
  float stops = mix(-8.0, 6.0, q.x);
  float scene = 0.18 * exp2(stops);
  float y = pow(toneMap(vec3(scene)).g, 1.0 / 2.2);
  float yy = 1.0 - q.y;
  float d = abs(yy - y) * size.y;
  vec3 c = mix(col * 0.25, vec3(0.05), 0.6);
  if (abs(stops) < 0.03 || abs(fract(stops) ) < 0.02) c += 0.06;           // a line per stop, mid grey brighter
  c = mix(c, vec3(1.0, 0.85, 0.3), clamp(1.5 - d, 0.0, 1.0));
  float yl = pow(clamp(scene * u.dip0.y / 2.5, 0.0, 1.0), 1.0 / 2.2);    // linear clip, for reference
  c = mix(c, vec3(0.4, 0.6, 1.0), clamp(1.0 - abs(yy - yl) * size.y, 0.0, 1.0) * 0.6);
  return c;
}

void main() {
  vec3 c = texture(inColor, vUV).rgb;
  int dbg = int(u.dip4.x + 0.5);
  vec3 bloom = texture(bloomTex, vUV).rgb / max(u.dip4.y, 1.0);
  vec3 hs = max(texture(halationTex, vUV).rgb - u.dip2.z, 0.0);
  vec3 hal = vec3(1.0, 0.32, 0.08) * dot(hs, vec3(0.6, 0.3, 0.1)) * u.dip2.y;
  if (dbg == 1) c = bloom;
  else if (dbg == 2) c = hal * 4.0;
  else c = mix(c, bloom, u.dip2.x) + hal;
  vec3 d = toneMap(c);
  if (dbg == 3) d = curvePlot(d);
  outC = vec4(d, 1.0);
}
