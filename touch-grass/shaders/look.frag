#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 12, before the grade: the recording medium (src/look.h) ---------------------------------------------
// What the picture is recorded on, after the camera made it (display-referred linear in, the same out):
//   frame        the format's aspect ratio inside the screen (black bars), cropped from the middle of the image;
//                film's rounded gate corners; gate weave (the frame shifting in the gate, a new offset per frame)
//   burned-in    the camera's own text (date, REC, CCTV camera name + clock, body cam ID): part of the recorded
//   text (OSD)   signal, so the tape blurs and smears it like everything else
//   1 digital    a grid of square pixels look_lines tall, each the average of the image over it (box filter)
//     pixels
//   2/3 video    look_lines scan lines; along a line the signal's bandwidth: luma and colour low-passed separately
//     lines      (TV lines -> a Gaussian), colour delayed; interlaced: odd lines are the other field, half a frame
//                older (from the velocity buffer: moving edges comb)
//   2 analog     tape noise from the SNR (luma streaky along the line, colour noise coarser and 4 dB worse), the
//     tape       timebase wobbling the lines, head switching noise at the bottom, dropouts (white streaks)
//   4 film       grain in density (stops), strongest in the shadows like a negative's, a new grain field each frame;
//                exposure flicker between frames
//   palette      monochrome, Game Boy Camera greens, 4 greys or N levels per channel, with ordered dither on the
//                format's own pixels
// All randomness is per recorded frame (u.lk5.y), so a held frame (look_fps) holds still.
layout(set = 0, binding = 3) uniform sampler2D fontTex;

vec3 toG(vec3 c) { return pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2)); }
vec3 toL(vec3 g) { return pow(clamp(g, 0.0, 1.0), vec3(2.2)); }
vec3 yuvOf(vec3 g) { float y = dot(g, vec3(0.299, 0.587, 0.114)); return vec3(y, (g.b - y) * 0.565, (g.r - y) * 0.713); }
vec3 rgbOf(vec3 v) { float r = v.x + v.z * 1.403, b = v.x + v.y * 1.773; return vec3(r, (v.x - 0.299 * r - 0.114 * b) / 0.587, b); }
float hh(vec3 p) { return h01(pcg(uint(int(p.x) + 4096) * 73856093u ^ uint(int(p.y) + 4096) * 19349663u ^ uint(p.z) * 83492791u)); }

vec2 S, fsz, off;   // screen px, frame size px, frame offset px
float A, F;         // screen and frame aspect

// ---- burned-in text -------------------------------------------------------------------------------------------
int osdChar(int s, int i) {
  int f = s * 8 + i / 3;
  int bits = int(u.osdS[f >> 2][f & 3]);
  return (bits >> (8 * (i % 3))) & 255;
}
float glyph(int s, int n, vec2 q) {   // q in font pixels from the string's top left; 6 px per character
  if (q.x < 0.0 || q.y < 0.0 || q.y >= 11.0) return 0.0;
  int i = int(q.x) / 6;
  if (i >= n) return 0.0;
  int c = osdChar(s, i), gx = int(q.x) - i * 6, gy = int(q.y);
  if (c == 1) { vec2 d = vec2(gx, gy) + 0.5 - vec2(2.5, 5.5); return dot(d, d) < 6.5 ? 1.0 : 0.0; }   // REC dot
  if (c == 2) return (gx >= 1 && gx <= 4 && abs(float(gy) - 5.5) < 4.0 - float(gx - 1) * 1.0) ? 1.0 : 0.0;   // play triangle
  if (c < 33 || c > 126 || gx > 5) return 0.0;
  int g = c - 32;
  return texelFetch(fontTex, ivec2((g % 16) * 32 + gx, (g / 16) * 32 + gy), 0).r;
}
vec4 osdAt(vec2 fuv) {
  int style = int(u.lk5.x + 0.5);
  if (style == 0) return vec4(0.0);
  vec2 p = fuv * fsz;
  float k = u.lk5.w, m = fsz.y * 0.055;
  vec3 col = style == 4 ? vec3(1.0, 0.42, 0.08) : vec3(1.0);
  for (int s = 0; s < 4; s++) {
    int n = int(u.osdL[s] + 0.5);
    if (n == 0) continue;
    float w = float(n) * 6.0 * k;
    vec2 o = vec2((s & 1) == 0 ? m * 1.3 : fsz.x - m * 1.3 - w, s < 2 ? m : fsz.y - m - 11.0 * k);
    vec2 q = (p - o) / k;
    if (q.x < -1.0 || q.y < -1.0 || q.x > float(n) * 6.0 + 2.0 || q.y > 12.0) continue;
    q = floor(q);
    float a = glyph(s, n, q);
    if (a > 0.5) {
      int c = osdChar(s, int(q.x) / 6);
      return vec4(c == 1 ? vec3(1.0, 0.1, 0.05) : col, 1.0);
    }
    if (style != 4 && glyph(s, n, q - 1.0) > 0.5) return vec4(0.0, 0.0, 0.0, 0.75);   // drop shadow
    if (style == 4) {   // a date imprint is exposed onto the film by LEDs: a soft glow round the digits
      float gl = glyph(s, n, q + vec2(1, 0)) + glyph(s, n, q - vec2(1, 0)) + glyph(s, n, q + vec2(0, 1)) + glyph(s, n, q - vec2(0, 1));
      if (gl > 0.5) return vec4(col * 0.8, 0.35);
    }
  }
  return vec4(0.0);
}

// the recorded image at a frame position (the middle of the camera's picture, cropped to the frame's aspect)
vec2 imgUV(vec2 fuv) {
  return F < A ? vec2(0.5 + (fuv.x - 0.5) * F / A, fuv.y) : vec2(fuv.x, 0.5 + (fuv.y - 0.5) * A / F);
}
vec3 src(vec2 fuv) {
  vec3 c = texture(inColor, imgUV(fuv)).rgb;
  vec4 o = osdAt(fuv);
  return mix(c, toL(o.rgb), o.a);
}

const float BAYER4[16] = float[16](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5);

void main() {
  S = u.cam3.xy;
  A = S.x / S.y;
  F = u.lk0.z > 0.0 ? u.lk0.z : A;
  fsz = F < A ? vec2(S.y * F, S.y) : vec2(S.x, S.x / F);
  off = (S - fsz) * 0.5;
  vec2 pix = gl_FragCoord.xy;
  if (u.lk5.z > 0.5 && vUV.x < 0.5) {   // split debug: the left half as the camera made it
    outC = vec4(texture(inColor, vUV).rgb * (abs(pix.x - S.x * 0.5) < 2.0 ? 0.0 : 1.0), 1.0);
    return;
  }
  vec2 fuv = (pix - off) / fsz;
  // the frame: bars outside it, film gate corners
  vec2 fp = pix - off, h = fsz * 0.5;
  float rr = u.lk3.w * fsz.y;
  vec2 q = abs(fp - h) - (h - rr);
  float outside = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - rr;
  float mask = clamp(0.5 - outside, 0.0, 1.0);
  if (mask <= 0.0) { outC = vec4(0.0, 0.0, 0.0, 1.0); return; }
  fuv -= u.lk3.xy / fsz;   // gate weave
  int fmt = int(u.lk0.x + 0.5);
  float lines = u.lk0.y > 0.5 ? u.lk0.y : fsz.y;
  float frame = u.lk5.y, t = u.camPos.w;
  vec2 dpx = pix;    // the pixel the dither works on
  vec3 g;            // gamma encoded
  if (fmt == 1) {
    vec2 grid = vec2(floor(lines * F + 0.5), lines);
    vec2 cell = floor(fuv * grid), c0 = (cell + 0.5) / grid;
    vec3 acc = vec3(0.0);
    for (int i = 0; i < 4; i++) acc += src(c0 + (vec2(i & 1, i >> 1) - 0.5) * 0.5 / grid);
    g = toG(acc * 0.25);
    dpx = cell;
  } else if (fmt == 2 || fmt == 3) {
    float line = floor(clamp(fuv.y, 0.0, 0.9999) * lines);
    vec2 base = vec2(fuv.x, (line + 0.5) / lines);
    bool tape = fmt == 2;
    float tr = tape ? u.lk2.x : 0.0, fr = frame * 8.0;
    if (tr > 0.0) {   // timebase error: the lines wobble sideways, worst at the head switch at the bottom
      base.x += tr * (vnoise(vec2(line * 0.045, t * 2.3)) - 0.5) * 0.0025;
      float hs = smoothstep(lines * 0.982, lines, line);
      base.x += hs * tr * (0.012 + 0.02 * hh(vec3(line, fr + 7.0, 0.0)));
    }
    vec2 vel = vec2(0.0);
    if (u.lk0.w > 0.5 && (int(line) & 1) == 1) vel = velocityAt(imgUV(base)) * 0.5;   // the other field, half a frame back
    base += vel;
    // bandwidth: a Gaussian along the line, sigma 0.3 of a cycle (TVL counts lines per picture height)
    float sl = u.lk1.x > 0.0 ? 0.6 / (u.lk1.x * F) : 0.0, sc = u.lk1.y > 0.0 ? 0.6 / (u.lk1.y * F) : sl;
    float Y = 0.0, wy = 0.0;
    vec2 C = vec2(0.0); float wc = 0.0;
    for (int i = -4; i <= 4; i++) {
      float x = float(i) * 0.5;   // in sigmas
      float w = exp(-0.5 * x * x);
      vec2 dy = vec2(0.0, ((i & 1) == 0 ? -0.25 : 0.25) / lines);   // and over the line's height (no aliasing)
      Y += yuvOf(toG(src(base + dy + vec2(x * sl, 0.0)))).x * w; wy += w;
      C += yuvOf(toG(src(base + dy + vec2(x * sc - u.lk1.z, 0.0)))).yz * w; wc += w;
    }
    Y /= wy; C /= wc;
    if (tape && u.lk1.w > 0.0) {   // tape noise: luma correlated over ~3 px along the line, colour over ~40 px
      float nx = fuv.x * fsz.x / 3.0, cx = fuv.x * fsz.x / 40.0;
      float n = mix(hh(vec3(floor(nx), line, fr)), hh(vec3(floor(nx) + 1.0, line, fr)), fract(nx));
      n += mix(hh(vec3(floor(nx), line, fr + 1.0)), hh(vec3(floor(nx) + 1.0, line, fr + 1.0)), fract(nx)) - 1.0;
      Y += n * 2.45 * u.lk1.w;
      vec2 cn = vec2(mix(hh(vec3(floor(cx), line, fr + 2.0)), hh(vec3(floor(cx) + 1.0, line, fr + 2.0)), fract(cx)),
                     mix(hh(vec3(floor(cx), line, fr + 3.0)), hh(vec3(floor(cx) + 1.0, line, fr + 3.0)), fract(cx))) - 0.5;
      C += cn * 3.46 * u.lk1.w * 1.6;
      if (hh(vec3(line, fr + 4.0, 1.0)) < u.lk2.y) {   // a dropout: oxide missing for a stretch of this line
        float x0 = hh(vec3(line, fr + 5.0, 1.0)), len = 0.01 + 0.08 * hh(vec3(line, fr + 6.0, 1.0));
        float d = smoothstep(x0, x0 + 0.004, fuv.x) * (1.0 - smoothstep(x0 + len, x0 + len + 0.01, fuv.x));
        Y = mix(Y, 0.85 + 0.15 * hh(vec3(floor(fuv.x * 200.0), line, fr + 7.0)), d * 0.9); C *= 1.0 - d;
      }
    }
    g = rgbOf(vec3(Y, C));
  } else g = toG(src(fuv));
  g = mix(g, vec3(dot(g, vec3(0.299, 0.587, 0.114))), u.lk4.x);
  vec3 lin = toL(g);
  if (u.lk2.z > 0.0) {   // film grain, in stops of density
    vec2 gp = fuv * fsz / max(u.lk2.w, 0.2) + vec2(fract(frame * 0.6180339) * 517.0, fract(frame * 0.7548776) * 733.0);
    float n = (vnoise(gp) - 0.5) * 2.4 + (vnoise(gp * 2.13 + 9.1) - 0.5) * 1.2;
    float l = luma(lin);
    lin *= exp2(n * u.lk2.z * mix(1.6, 0.45, sqrt(clamp(l, 0.0, 1.0))));
  }
  lin *= u.lk3.z;   // flicker
  int pal = int(u.lk4.y + 0.5);
  if (pal > 0) {
    ivec2 bp = ivec2(dpx) & 3;
    float d = mix(0.5, (BAYER4[bp.y * 4 + bp.x] + 0.5) / 16.0, u.lk4.w);
    vec3 e = toG(lin);
    if (pal == 3) {
      float L = max(u.lk4.z - 1.0, 1.0);
      e = clamp(floor(e * L + d), 0.0, L) / L;
    } else {
      float v = clamp(floor(dot(e, vec3(0.299, 0.587, 0.114)) * 3.0 + d), 0.0, 3.0);
      if (pal == 1) {   // the Game Boy screen's four greens (as gamma-encoded colours)
        vec3 P0 = vec3(0.06, 0.22, 0.06), P1 = vec3(0.19, 0.38, 0.19), P2 = vec3(0.55, 0.67, 0.06), P3 = vec3(0.61, 0.74, 0.06);
        e = v < 0.5 ? P0 : v < 1.5 ? P1 : v < 2.5 ? P2 : P3;
      } else e = vec3(v / 3.0);
    }
    lin = toL(e);
  }
  outC = vec4(lin * mask, 1.0);
}
