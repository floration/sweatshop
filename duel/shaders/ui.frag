#version 450
// uv.x < 0 is a solid fill, otherwise a glyph from the font atlas.
// vDither > 0.5: a 1x1 checkerboard, every other screen pixel left out (greyed-out HUD items)
// vNoise > 0: TV static, a random grey per 2x2 pixel block (vNoise = the frame's seed) times the colour
layout(set = 0, binding = 0) uniform sampler2D font;
layout(location = 0) in vec4 vC;
layout(location = 1) in vec2 vUV;
layout(location = 2) in float vDither;
layout(location = 3) in float vNoise;
layout(location = 0) out vec4 o;
uint hashU(uint x) {
  x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
  return x;
}
void main() {
  if (vNoise < 0.0) {
    // film grain (goochie, the menu): monochrome Gaussian noise, one value per screen pixel, unblurred (goochie),
    // shown as grey around 50% (std 0.2) at the colour's alpha (12%)
    uvec2 q = uvec2(ivec2(gl_FragCoord.xy) + 4096);
    uint h = hashU(q.x * 1973u + hashU(q.y * 9277u + uint(-vNoise) * 26699u));
    float u1 = (float(h & 0xffffu) + 1.0) / 65537.0, u2 = float(h >> 16) / 65535.0;
    float n = sqrt(-2.0 * log(u1)) * cos(6.2831853 * u2);  // (Box-Muller: a standard normal)
    o = vec4(vec3(clamp(0.5 + n * 0.2, 0.0, 1.0)), vC.a);
    return;
  }
  if (vDither > 0.5 && ((int(gl_FragCoord.x) + int(gl_FragCoord.y)) & 1) == 1) discard;
  if (vNoise > 0.0) {
    uvec2 b = uvec2(gl_FragCoord.xy) / 2u;
    uint h = hashU(b.x * 1973u + hashU(b.y * 9277u + uint(vNoise) * 26699u));
    float g = float(h & 0xffffu) / 65535.0;
    o = vec4(vC.rgb * g, vC.a);
    return;
  }
  float a = vC.a;
  if (vUV.x >= 0.0) a *= texture(font, vUV).r;
  o = vec4(vC.rgb, a);
}
