// Stage 10 tone curves: scene-referred linear Rec.709 in, display-referred linear 0..1 out.
//
// ---- GT7 tone mapping ----------------------------------------------------------------------------------------------
// Port of gt7_tone_mapping.cpp, Polyphony Digital, SIGGRAPH 2025 "Physics and Math of Shading" course supplemental
// (https://blog.selfshadow.com/publications/s2025-shading-course/pdi/supplemental/gt7_tone_mapping.cpp).
// MIT License, Copyright (c) 2025 Polyphony Digital Inc.
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
// to permit persons to whom the Software is furnished to do so, subject to the following conditions: The above
// copyright notice and this permission notice shall be included in all copies or substantial portions of the
// Software. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED.
//
// How it works: a per-channel curve (power toe, linear middle, exponential shoulder up to the display peak) maps
// each of R, G, B ("skewed" colour, which desaturates highlights naturally). Separately the colour is taken to
// ICtCp, a perceptually uniform space: the intensity from the skewed result, the chroma from the original, faded
// out as the intensity approaches the display's peak (fade 0.98 -> 1.16). The two results are blended 60/40 and
// limited to the peak. Units: 1.0 = 100 cd/m2, input in linear Rec.2020; the SDR version targets a 250 cd/m2
// paper white and divides by it. This file uses the ICtCp variant (the source's default).
// Our scene is linear Rec.709, scaled by tm_scene_nits (what 1.0 is in cd/m2), converted to Rec.2020 and back.

float gtSmoothStep(float x, float e0, float e1) {
  if (e1 <= e0) return x < e0 ? 0.0 : 1.0;
  float t = clamp((x - e0) / (e1 - e0), 0.0, 1.0);
  return t * t * (3.0 - 2.0 * t);
}
float gtChromaCurve(float x, float a, float b) { return 1.0 - gtSmoothStep(x, a, b); }

// GTToneMappingCurveV2: peak P, alpha, mid (grey) point, linear section, toe strength
float gtCurve(float x, float P, float alpha, float mid, float lin, float toe) {
  if (x < 0.0) return 0.0;
  float k = (lin - 1.0) / (alpha - 1.0);
  float kA = P * lin + P * k, kB = -P * k * exp(lin / k), kC = -1.0 / (k * P);
  if (x < lin * P) {
    float wl = gtSmoothStep(x, 0.0, mid);
    float toeMapped = mid * pow(x / mid, toe);
    return (1.0 - wl) * toeMapped + wl * x;
  }
  return kA + kB * exp(x * kC);
}

// SMPTE ST 2084 (PQ), on values where 1.0 = 100 cd/m2
const float PQ_M1 = 0.1593017578125, PQ_M2 = 78.84375, PQ_C1 = 0.8359375, PQ_C2 = 18.8515625, PQ_C3 = 18.6875;
const float PQ_REF = 100.0 / 10000.0;
vec3 pqInverseEotf(vec3 v) {
  vec3 y = pow(max(v * PQ_REF, 0.0), vec3(PQ_M1));
  return pow((PQ_C1 + PQ_C2 * y) / (1.0 + PQ_C3 * y), vec3(PQ_M2));
}
vec3 pqEotf(vec3 n) {
  vec3 p = pow(max(n, 0.0), vec3(1.0 / PQ_M2));
  return pow(max(p - PQ_C1, 0.0) / (PQ_C2 - PQ_C3 * p), vec3(1.0 / PQ_M1)) / PQ_REF;
}
// ICtCp (ITU-R BT.2100) from linear Rec.2020, integer / 4096 coefficients (GLSL matrices are column-major)
const mat3 RGB_TO_LMS = mat3(1688.0, 683.0, 99.0, 2146.0, 2951.0, 309.0, 262.0, 462.0, 3688.0) / 4096.0;
const mat3 LMS_TO_ICTCP = mat3(2048.0, 6610.0, 17933.0, 2048.0, -13613.0, -17390.0, 0.0, 7003.0, -543.0) / 4096.0;
vec3 rgbToICtCp(vec3 rgb) { return LMS_TO_ICTCP * pqInverseEotf(RGB_TO_LMS * rgb); }
vec3 iCtCpToRgb(vec3 i) { return inverse(RGB_TO_LMS) * pqEotf(inverse(LMS_TO_ICTCP) * i); }

// Rec.709 <-> Rec.2020 primaries (both linear, D65)
const mat3 REC709_TO_2020 = mat3(0.6274040, 0.0690970, 0.0163916, 0.3292820, 0.9195400, 0.0880132, 0.0433136, 0.0113612, 0.8955950);

vec3 gt7ToneMap(vec3 scene709) {
  float target = u.dip0.z;                                   // SDR: 250 cd/m2 -> 2.5
  vec3 rgb = REC709_TO_2020 * (max(scene709, 0.0) * u.dip0.y);
  vec3 ucs = rgbToICtCp(rgb);
  vec3 skewed;
  for (int i = 0; i < 3; i++) skewed[i] = gtCurve(rgb[i], target, u.dip1.x, u.dip1.y, u.dip1.z, u.dip1.w);
  vec3 skewedUcs = rgbToICtCp(skewed);
  float targetUcs = rgbToICtCp(vec3(target)).x;
  float chroma = gtChromaCurve(ucs.x / targetUcs, 0.98, 1.16);
  vec3 scaled = iCtCpToRgb(vec3(skewedUcs.x, ucs.yz * chroma));
  vec3 outc = min(mix(skewed, scaled, 0.6), vec3(target)) / target;   // blend ratio 0.6, then SDR correction 1/target
  return clamp(inverse(REC709_TO_2020) * outc, 0.0, 1.0);
}

// ---- the others ----------------------------------------------------------------------------------------------------
vec3 acesFit(vec3 c) { return clamp((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0); }

// A video camera's highlight handling: the image is gamma encoded, then above the knee the signal is compressed
// smoothly (same slope at the knee, approaching white) instead of clipping. Per channel, like a camera's knee.
vec3 videoKnee(vec3 c) {
  vec3 e = pow(max(c, 0.0), vec3(1.0 / 2.2));
  float k = u.dip0.w;
  vec3 over = max(e - k, 0.0);
  e = mix(e, k + (1.0 - k) * (1.0 - exp(-over / (1.0 - k))), step(k, e));
  return pow(clamp(e, 0.0, 1.0), vec3(2.2));
}
// highlights fade toward white as they approach the top (what film / cameras do; GT7 has its own version)
vec3 highlightDesat(vec3 d) {
  float l = dot(d, vec3(0.2126, 0.7152, 0.0722));
  return mix(d, vec3(l), smoothstep(0.6, 1.0, l) * u.dip2.w);
}
vec3 toneMap(vec3 scene) {
  int m = int(u.dip0.x + 0.5);
  if (m == 0) return gt7ToneMap(scene);
  vec3 s = scene * u.dip0.y / 2.5;   // same exposure meaning as GT7 at its default: 250 cd/m2 = 1.0
  if (m == 1) return highlightDesat(acesFit(s));
  if (m == 2) return highlightDesat(videoKnee(s));
  return clamp(s, 0.0, 1.0);
}
