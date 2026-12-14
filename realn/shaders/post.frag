#version 450
// Final pass: the finished frame (blended normally) is snapped, pixel by pixel, to the fixed 32-colour palette.
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(location = 0) out vec4 o;

const vec3 PAL[32] = vec3[32](
  vec3(0x2f, 0x25, 0x56), vec3(0x58, 0x4c, 0x84), vec3(0x82, 0x7c, 0xaf), vec3(0xae, 0xab, 0xd3), vec3(0xce, 0xcf, 0xf0),
  vec3(0xff, 0xff, 0xff), vec3(0xc9, 0xff, 0xbf), vec3(0x78, 0xd8, 0xb7), vec3(0x34, 0xad, 0xa1), vec3(0x25, 0x7d, 0x9b),
  vec3(0x25, 0xbc, 0xc6), vec3(0xa0, 0xff, 0xf0), vec3(0x84, 0xa5, 0x94), vec3(0xcf, 0xd3, 0xaf), vec3(0xff, 0xf2, 0xd1),
  vec3(0xff, 0xd9, 0xae), vec3(0xff, 0xa5, 0x82), vec3(0xff, 0x80, 0x7e), vec3(0xff, 0x54, 0x70), vec3(0x98, 0x58, 0x68),
  vec3(0xb7, 0x84, 0x82), vec3(0xdd, 0xa4, 0x9f), vec3(0xe0, 0xbd, 0xc1), vec3(0x77, 0x89, 0xef), vec3(0x5e, 0xc1, 0xff),
  vec3(0xba, 0xe6, 0xff), vec3(0xe2, 0xd3, 0xff), vec3(0xbe, 0x9b, 0xff), vec3(0x99, 0x68, 0xe2), vec3(0xff, 0x9b, 0xb6),
  vec3(0xff, 0xcc, 0xdc), vec3(0xff, 0xea, 0xf6));

vec3 toLin(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
vec3 oklab(vec3 srgb) {
  vec3 c = toLin(srgb);
  vec3 lms = vec3(0.4122214708 * c.r + 0.5363325363 * c.g + 0.0514459929 * c.b,
                  0.2119034982 * c.r + 0.6806995451 * c.g + 0.1073969566 * c.b,
                  0.0883024619 * c.r + 0.2817188376 * c.g + 0.6299787005 * c.b);
  lms = pow(max(lms, vec3(0.0)), vec3(1.0 / 3.0));
  return vec3(0.2104542553 * lms.x + 0.7936177850 * lms.y - 0.0040720468 * lms.z,
              1.9779984951 * lms.x - 2.4285922050 * lms.y + 0.4505937099 * lms.z,
              0.0259040371 * lms.x + 0.7827717662 * lms.y - 0.8086757660 * lms.z);
}
void main() {
  vec3 col = clamp(texelFetch(scene, ivec2(gl_FragCoord.xy), 0).rgb, 0.0, 1.0);
  // matched in OKLab (perceptual) with hue weighted up: plain RGB distance sends every dark-ish colour to the
  // darkest swatch (#2f2556), which turned half the screen near-black
  vec3 L = oklab(col);
  float best = 1e20; vec3 bc = PAL[0];
  for (int i = 0; i < 32; i++) {
    vec3 P = oklab(PAL[i] / 255.0);
    vec3 d = L - P;
    float e = d.x * d.x + 2.0 * (d.y * d.y + d.z * d.z);   // hue counts double, so greens stay green
    if (e < best) { best = e; bc = PAL[i]; }
  }
  o = vec4(bc / 255.0, 1.0);
}
