#version 450
// Composites the clean scene over a graph-paper background, then paints the infection on top from the CPU-side
// infection field (a 256x256 toroidal grid that follows the camera): warped edges, a burning rim, pulsing veins and
// eyes that open in the thick of it and watch the pen. Finishes with aberration, glitch slices, vignette and grain.
layout(set = 0, binding = 0) uniform sampler2D sceneTex;
layout(set = 0, binding = 1) uniform sampler2D fieldTex;
layout(push_constant) uniform P {
  vec4 a;  // res.xy, time, danger
  vec4 b;  // cam.xy (world at screen centre), world units per pixel, field span (world units)
  vec4 c;  // pen world xy, glitch, white flash
  vec4 d;  // death 0..1, heartbeat pulse 0..1, red flash, title mode
  vec4 e;  // chapter background colour, drafting
  vec4 f;  // chapter grid colour
} pc;
layout(location = 0) out vec4 o;

float hash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float vnoise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  vec2 u = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash(i), hash(i + vec2(1, 0)), u.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), u.x), u.y);
}
float fbm(vec2 p) {
  float s = 0.0, m = 0.5;
  for (int i = 0; i < 4; i++) { s += vnoise(p) * m; p = p * 2.03 + vec2(17.1, 9.7); m *= 0.5; }
  return s;
}

void main() {
  vec2 res = pc.a.xy;
  float time = pc.a.z, danger = pc.a.w, upp = pc.b.z, span = pc.b.w;
  float glitch = pc.c.z, death = pc.d.x, heart = pc.d.y;
  vec2 fc = gl_FragCoord.xy;

  // glitch: horizontal slices jump sideways
  float band = floor(fc.y / (6.0 + 30.0 * hash(vec2(floor(time * 13.0), 3.0))));
  float hb = hash(vec2(band, floor(time * 17.0)));
  if (hb < glitch * 0.35) fc.x += (hash(vec2(band, 7.0 + floor(time * 9.0))) - 0.5) * 90.0 * glitch;

  vec2 world = pc.b.xy + (fc - res * 0.5) * upp;
  float n1 = fbm(world * 0.010 + vec2(0.0, time * 0.04));
  float n2 = fbm(world * 0.027 - vec2(time * 0.07, 0.0));
  vec2 warp = vec2(n1 - 0.5, n2 - 0.5) * 46.0;
  float f = texture(fieldTex, (world + warp) / span).r;
  float fd = f + (n2 - 0.5) * 0.10;

  // background: deep ink-blue with faint graph-paper dots
  vec2 uvc = (fc - res * 0.5) / res.y;
  vec3 bg = mix(pc.e.rgb, pc.e.rgb * 0.56, clamp(length(uvc) * 1.3, 0.0, 1.0));
  bg *= 0.92 + 0.16 * fbm(world * 0.004 + 7.0);  // faint paper mottling
  vec2 g = abs(fract(world / 48.0 + 0.5) - 0.5) * 48.0 / upp;
  float dotm = 1.0 - smoothstep(0.6, 1.6, length(g));
  bg += pc.f.rgb * dotm * 0.55;
  vec2 g2 = abs(fract(world / 240.0 + 0.5) - 0.5) * 240.0 / upp;
  bg += pc.f.rgb * 0.6 * (1.0 - smoothstep(0.0, 1.2, min(g2.x, g2.y))) * 0.35;

  // scene: ripple near the rot, chromatic aberration that grows with danger
  vec2 uv = fc / res;
  float near = smoothstep(0.0, 0.08, f) * (1.0 - smoothstep(0.08, 0.2, f));
  uv += vec2(sin(world.y * 0.06 + time * 3.1), cos(world.x * 0.05 + time * 2.7)) * near * 3.0 / res;
  vec2 dir = uvc * vec2(res.y / res.x, 1.0);
  float ca = (0.4 + danger * 4.0 + glitch * 12.0 + death * 10.0) / res.y;
  vec4 sc = texture(sceneTex, uv);
  float sr = texture(sceneTex, uv + dir * ca).r;
  float sb = texture(sceneTex, uv - dir * ca).b;
  sc.r = max(sc.r, sr * 0.9 + sc.r * 0.1);
  sc.b = max(sc.b, sb * 0.9 + sc.b * 0.1);
  vec3 col = bg * (1.0 - sc.a) + sc.rgb;

  // the infection
  float aa = max(fwidth(fd), 0.002) * 1.2;
  float m = smoothstep(0.075 - aa, 0.075 + aa, fd);
  float rim = smoothstep(0.03, 0.075, fd) * (1.0 - smoothstep(0.075, 0.16, fd));
  float halo = smoothstep(0.0, 0.075, f) * (1.0 - m);
  float deep = smoothstep(0.15, 0.7, f);
  float vr = 1.0 - abs(fbm(world * 0.022 + vec2(time * 0.03, -time * 0.02)) * 2.0 - 1.0);
  float veins = pow(vr, 9.0);
  float vr2 = 1.0 - abs(fbm(world * 0.06 + 31.0) * 2.0 - 1.0);
  veins += pow(vr2, 14.0) * 0.6;
  vec3 body = mix(vec3(0.020, 0.004, 0.010), vec3(0.075, 0.006, 0.022), n1 * n1 * 2.0);
  body *= 0.8 + 0.4 * fbm(world * 0.05 + time * 0.2);
  float pulse = 0.35 + 0.65 * heart;
  body += vec3(0.95, 0.04, 0.09) * veins * pulse * (0.25 + 0.75 * deep);

  // eyes in the deep rot, watching the pen
  vec2 cellP = world / 92.0;
  vec2 cid = floor(cellP);
  float eyeAmt = 0.0;
  vec3 eyeCol = vec3(0.0);
  if (deep > 0.05) {
    float h = hash(cid + 0.37);
    if (h > 0.55) {
      vec2 ctr = (cid + 0.5 + (vec2(hash(cid + 1.7), hash(cid + 9.1)) - 0.5) * 0.4) * 92.0;
      float ef = textureLod(fieldTex, ctr / span, 0.0).r;
      float R = 15.0 + 9.0 * hash(cid + 4.4);
      float cyc = sin(time * (0.35 + h * 0.5) + h * 40.0);
      float open = smoothstep(0.1, 0.6, cyc) * smoothstep(0.35, 0.65, ef);
      open = max(open, smoothstep(0.35, 0.65, ef) * danger * 0.9);
      vec2 lp = world - ctr;
      float lid = R * 0.55 * open * (1.0 - (lp.x / R) * (lp.x / R));
      float ein = clamp((lid - abs(lp.y)) / upp + 0.5, 0.0, 1.0) * step(abs(lp.x), R);
      if (ein > 0.0) {
        vec2 look = normalize(pc.c.xy - ctr + 0.001) * R * 0.38;
        vec2 ip = lp - look;
        float iris = 1.0 - smoothstep(R * 0.42 - upp, R * 0.42 + upp, length(ip));
        float pupil = 1.0 - smoothstep(-upp, upp, abs(ip.x) - R * 0.07 * (1.0 + danger) + abs(ip.y) * 0.05);
        pupil *= step(abs(ip.y), R * 0.38);
        vec3 sclera = vec3(0.55, 0.50, 0.40) * (0.75 + 0.25 * vnoise(lp * 0.4));
        sclera *= 1.0 - 0.6 * pow(abs(lp.x / R), 2.0);
        vec3 ic = mix(vec3(1.0, 0.25, 0.05), vec3(0.6, 0.0, 0.02), length(ip) / (R * 0.42));
        eyeCol = mix(sclera, ic * (1.2 + heart), iris);
        eyeCol = mix(eyeCol, vec3(0.0), pupil * iris);
        eyeAmt = ein;
      }
    }
  }
  body = mix(body, eyeCol, eyeAmt);
  float flick = 0.75 + 0.25 * sin(time * 23.0 + n2 * 20.0);
  col = mix(col, body, m);
  col += vec3(1.0, 0.16, 0.08) * rim * flick * (0.9 + heart * 0.5);
  col += vec3(0.45, 0.01, 0.05) * halo * 0.5;

  // vignette, red pulse, flashes
  float vig = smoothstep(1.15, 0.25, length(uvc) * (1.0 + danger * 0.35));
  col *= mix(1.0, vig, 0.55 + danger * 0.35);
  col += vec3(0.40, 0.0, 0.03) * (1.0 - vig) * danger * (0.4 + 0.6 * heart);
  col += vec3(0.6, 0.0, 0.04) * pc.d.z;
  col += vec3(1.0) * pc.c.w;
  if (death > 0.0) {
    float lum = dot(col, vec3(0.3, 0.55, 0.15));
    col = mix(col, vec3(lum * 1.3, lum * 0.15, lum * 0.2), death * 0.85);
    col *= 1.0 - death * 0.35;
  }
  col += (hash(fc + fract(time * 7.13) * 100.0) - 0.5) * (0.025 + danger * 0.04);
  // soft highlight roll-off
  col = max(col, 0.0);
  col = mix(col, 1.0 - exp(-col * 1.6) * 0.98, smoothstep(0.6, 1.4, col));
  o = vec4(col, 1.0);
}
