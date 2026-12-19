#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "lens_common.glsl"
// ---- Stage 6: camera lens simulation (HDR in, HDR out) -----------------------------------------------------------
// Projection (rectilinear / fisheye), radial distortion, lateral chromatic aberration, natural + optical
// vignetting and edge softness, in one pass at output resolution reading the (render_scale) scene image.
// Lateral CA and edge softness share the same taps: each tap is one wavelength (blue..red, weighted so white
// stays white) at its own magnification, and at its own spot of a small fixed disk whose size grows toward the
// corners. The disk is the same every frame, so nothing shimmers. Where neither is needed (the middle of the
// frame, or the "ideal" profile) a pixel takes a single tap.
// Later in this stage: depth of field (sceneDepth), bloom / veiling glare, flares.

vec3 spectral(float l) {   // l: 0 = blue end .. 1 = red end
  return vec3(exp(-pow((l - 0.82) / 0.24, 2.0)), exp(-pow((l - 0.5) / 0.2, 2.0)), exp(-pow((l - 0.18) / 0.24, 2.0)));
}

void main() {
  int proj = int(u.lens0.x + 0.5);
  float ca = u.lens1.z;
  int dbg = int(u.lens2.w + 0.5);
  float rn = lensCornerRadius(vUV);
  float blur = u.lens2.z * rn * rn;   // px, grows with the square of the radius like field curvature
  vec2 opx = 1.0 / u.fogP.yz;

  if (dbg == 4 && vUV.x < 0.5) {   // split view: the plain scene render (no lens) on the left
    outC = vec4(texture(inColor, vUV).rgb * (abs(vUV.x - 0.5) < opx.x * 1.5 ? 0.0 : 1.0), 1.0);
    if (abs(vUV.x - 0.5) < opx.x) outC = vec4(1.0);
    return;
  }

  LensSample c = lensMap(vUV, 1.0);
  int n = int(u.lens1.w + 0.5);
  if (ca * rn < 1e-5 && blur < 0.15) n = 1;
  int k = n == 12 ? 5 : n == 7 ? 3 : 2;   // decorrelates wavelength from disk position
  vec3 acc = vec3(0.0), wsum = vec3(0.0);
  for (int i = 0; i < n; i++) {
    float l = n == 1 ? 0.5 : (float(i) + 0.5) / float(n);
    vec3 w = n == 1 ? vec3(1.0) : spectral(l);
    vec2 off = vec2(0.0);
    if (n > 1 && blur > 0.0) {
      int j = (i * k) % n;
      float rad = sqrt((float(j) + 0.5) / float(n)), ang = float(j) * 2.39996323 + 0.4;
      off = vec2(cos(ang), sin(ang)) * rad * blur * opx;
    }
    LensSample s = (n == 1) ? c : lensMap(vUV + off, 1.0 + ca * (l - 0.5) * 2.0);
    acc += texture(inColor, s.uv).rgb * w * s.valid;
    wsum += w;
  }
  vec3 col = acc / wsum;

  float vNat = mix(1.0, lensNaturalVignette(proj, c.theta), u.lens2.x);
  float vOpt = 1.0 - u.lens2.y * pow(smoothstep(0.45, 1.1, rn), 1.5);
  float vig = vNat * vOpt;
  col *= vig;
  if (proj == LP_PLANET) {   // past the widest rendered ray: the sky model's own light in that direction
    float w = smoothstep(u.lens3.x - 0.05, u.lens3.x, c.raw);
    if (w > 0.0) {
      float t = min(c.raw, 3.14);
      vec3 d = normalize(u.camFwd.xyz * cos(t) + (u.camRight.xyz * c.dir.x - u.camUp.xyz * c.dir.y) * sin(t));
      col = mix(col, skyColor(d), w);
    }
  }

  if (dbg == 1) {   // distortion grid: straight lines in the world (rectilinear tangent space) and the image circle
    vec2 sq = lensSensor(vUV);
    vec2 tg = (length(sq) > 1e-7 ? normalize(sq) : vec2(0.0)) * tan(min(c.theta, 1.56));   // ray tangents
    vec2 g = abs(fract(tg * 4.0 + 0.5) - 0.5) / max(fwidth(tg * 4.0), 1e-5);
    float line = 1.0 - clamp(min(g.x, g.y), 0.0, 1.0);
    vec2 ax = abs(tg) / max(fwidth(tg), 1e-6);
    float axis = 1.0 - clamp(min(ax.x, ax.y), 0.0, 1.0);
    col = col * 0.35 + vec3(0.9) * line * 0.6 + vec3(1.0, 0.8, 0.2) * axis;
    float edge = c.valid * (1.0 - c.valid) * 4.0;
    col = mix(col, vec3(1.0, 0.1, 0.1), clamp(edge, 0.0, 1.0));
  } else if (dbg == 2) {   // vignetting: grey = total light falloff, yellow contours every 10 %
    float cont = abs(fract(vig * 10.0 + 0.5) - 0.5) / max(fwidth(vig * 10.0), 1e-5);
    col = mix(vec3(vig) * c.valid, vec3(1.0, 0.85, 0.2), 1.0 - clamp(cont, 0.0, 1.0));
  } else if (dbg == 3) {   // lateral CA: red-blue separation in scene pixels (black 0, white 4 px)
    vec2 a = lensMap(vUV, 1.0 + ca).uv, b = lensMap(vUV, 1.0 - ca).uv;
    float d = length((a - b) * vec2(textureSize(inColor, 0))) / 4.0;
    col = clamp(vec3(d * 3.0, d * 3.0 - 1.0, d * 3.0 - 2.0), 0.0, 1.0) * c.valid;
  }
  outC = vec4(col, 1.0);
}
