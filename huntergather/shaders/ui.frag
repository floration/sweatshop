#version 450
#include "heavens.glsl"
layout(set = 0, binding = 4) uniform sampler2D icons; layout(set = 0, binding = 5) uniform sampler2D font; layout(set = 0, binding = 9) uniform sampler2DArray photos; layout(set = 0, binding = 10) uniform sampler2DArray kinds;
layout(location = 0) in vec2 uv; layout(location = 1) in vec4 c; layout(location = 2) in vec4 k;   // k: half width, half height, corner radius, kind (0 box, 1 letter, 2 picture, 3 soft shadow, 4 box with a sheen, 5 ring, 6 photo, 7 something in the sky, 8 around a round window, 9 a star, 10 a finished picture of the sky, 11 a picture of a find that came in a family)
layout(location = 0) out vec4 o;
float box(vec2 p, vec2 b, float r) { vec2 q = abs(p) - b + r; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r; }
// The compass, a toy of thick shiny plastic: every part is a flat outline with a rounded edge, lit from the upper left. The case has the radius 1, y goes up
float cLoop(vec2 p) { return abs(length(p - vec2(0, 1.15)) - 0.150) - 0.052; }
float cRim(vec2 p) { return abs(length(p) - 0.885) - 0.115; }
float cTicks(vec2 p) { p = abs(p); if (p.x > p.y) p = p.yx; p.y -= clamp(p.y, 0.545, 0.665); return length(p) - 0.052; }
float cNeedle(vec2 p) { p = abs(p); const vec2 b = vec2(0.150, 0.610); float h = clamp(dot(p - vec2(b.x, 0), vec2(-b.x, b.y)) / dot(b, b), 0.0, 1.0); return length(p - vec2(b.x, 0) - h * vec2(-b.x, b.y)) * sign(p.x * b.y + p.y * b.x - b.x * b.y) - 0.018; }
float cHub(vec2 p) { return length(p) - 0.125; }
#define ROUNDED(name, f) vec3 name(vec2 p, float r) { const float e = 0.004; vec2 g = vec2(f(p + vec2(e, 0)) - f(p - vec2(e, 0)), f(p + vec2(0, e)) - f(p - vec2(0, e))); float t = clamp(1.0 + f(p) / r, 0.0, 1.0); return vec3(g / max(length(g), 1e-5) * t, sqrt(max(1.0 - t * t, 0.0))); }
ROUNDED(nLoop, cLoop) ROUNDED(nRim, cRim) ROUNDED(nTicks, cTicks) ROUNDED(nNeedle, cNeedle) ROUNDED(nHub, cHub)
vec3 toy(vec3 alb, vec3 n) { const vec3 L = normalize(vec3(-0.42, 0.62, 0.66)), H = normalize(L + vec3(0, 0, 1)); float d = dot(n, L); return alb * (0.70 + 0.38 * smoothstep(-0.5, 1.0, d)) + vec3(1.0, 0.99, 0.96) * (0.50 * pow(max(dot(n, H), 0.0), 60.0) * step(n.z, 0.995) + 0.10 * pow(1.0 - n.z, 2.0) * max(-n.y, 0.0)); }
vec2 turned(vec2 p, float a) { float x = cos(a), y = sin(a); return vec2(p.x * x - p.y * y, p.x * y + p.y * x); }      // a the other way round: that much clockwise is taken back
vec4 compass(vec2 p, float needle, float swing) {
    const vec2 pin = vec2(0, 1.15), S = vec2(0.045, -0.075); p = turned(p - pin, swing) + pin; float w = max(fwidth(p.x), fwidth(p.y)); vec2 q = turned(p, needle - swing);
    #define IN(d) clamp(0.5 - (d) / w, 0.0, 1.0)
    const vec3 blue = vec3(0.23, 0.63, 0.93), yellow = vec3(0.98, 0.74, 0.16), pink = vec3(0.96, 0.42, 0.53), white = vec3(0.985, 0.985, 1.0), dim = vec3(0.42, 0.50, 0.72);
    float l = length(p), a = IN(cLoop(p)); vec3 o_ = toy(yellow, nLoop(p, 0.052)) * (1.0 - 0.35 * smoothstep(1.12, 0.98, l));
    float disc = IN(l - 0.98); vec3 dial = white * (1.0 - 0.035 * (p.x * 0.5 - p.y * 0.8 + 0.6)); dial = mix(dial, dim, 0.42 * smoothstep(0.17, 0.0, 0.77 - length(p - S * 1.3)) + 0.16 * smoothstep(0.08, 0.0, 0.77 - l));
    dial = mix(dial, dim, 0.36 * smoothstep(0.07, -0.05, cTicks(p - S * 0.45))); dial = mix(dial, toy(yellow, nTicks(p, 0.052)), IN(cTicks(p)));
    dial = mix(dial, dim, 0.46 * smoothstep(0.09, -0.06, cNeedle(turned(p - S, needle - swing))));
    vec3 n = nNeedle(q, 0.055); n = normalize(n + vec3(sign(q.x) * 0.20 * smoothstep(0.0, 0.03, abs(q.x)), 0, 0)); n.xy = turned(n.xy, swing - needle); vec3 nc = toy(mix(blue, pink, clamp(0.5 + q.y / w, 0.0, 1.0)), n); dial = mix(dial, nc, IN(cNeedle(q)));
    dial = mix(dial, dim, 0.45 * smoothstep(0.07, -0.05, cHub(p - S * 0.5)) * IN(cNeedle(q))); dial = mix(dial, toy(white, nHub(p, 0.125)), IN(cHub(p)));
    dial += 0.10 * smoothstep(0.0, 0.02, 0.74 - l) * smoothstep(0.0, 0.03, length(p - vec2(0.30, -0.42)) - 0.98);      // the glass
    o_ = mix(o_, dial, disc); a = max(a, disc); float r = IN(cRim(p)); o_ = mix(o_, toy(blue, nRim(p, 0.115)), r); a = max(a, r);
    float sh = 0.34 * smoothstep(0.14, -0.14, min(length(p - vec2(0.02, -0.09)) - 1.0, cLoop(p - vec2(0.02, -0.07)))), all = a + sh * (1.0 - a); return vec4(mix(vec3(0.07, 0.19, 0.25), o_, a / max(all, 0.001)), all);
}
void main() {
    int m = int(k.w + 0.5); o = c; if (m == 12) { vec4 q = compass(uv, k.x, k.y); o = vec4(q.rgb, q.a * c.a); return; }
    if (m == 1) { float d = texture(font, uv).r, w = fwidth(d) * 0.75; o.a *= smoothstep(0.5 - w, 0.5 + w, d + k.x); return; }
    if (m == 2) { vec4 t = texture(icons, uv); o = vec4(mix(t.rgb, c.rgb, k.x), t.a * c.a); return; }
    if (m == 11) { vec4 t = texture(kinds, vec3(uv, k.y)); o = vec4(mix(t.rgb / max(t.a, 0.004), c.rgb, k.x), t.a * c.a); return; }
    if (m == 6) { o = vec4(texture(photos, vec3(uv, k.x)).rgb, c.a); return; }   // one of the player's photos
    if (m == 7) { vec4 h = heaven(int(k.x + 0.5), uv, k.y); h *= smoothstep(1.28, 1.02, max(abs(uv.x), abs(uv.y))) * c.a; float a = clamp(max(h.a, max(h.r, max(h.g, h.b))), 0.0, 1.0); o = vec4(h.rgb / max(a, 0.001), a); return; }
    if (m == 8) { float l = length(uv); o.a *= max(smoothstep(k.x - 1.0, k.x + 1.0, l), 0.55 * smoothstep(k.x * 0.80, k.x, l)); return; }
    if (m == 9) { float l = length(uv), a = mix(smoothstep(1.0, 0.0, l), smoothstep(1.0, 0.86, l) * (0.55 + 0.45 * l), k.x); o.a *= a * a; return; }
    if (m == 10) { o = vec4(skyPicture(int(k.x + 0.5), uv, k.y), c.a); return; }
    float d = box(uv, k.xy, k.z), w = max(fwidth(d), 0.0001);
    if (m == 3) { o.a *= smoothstep(k.z * 0.9, -k.z * 0.9, d + k.z * 0.6); o.a *= o.a / max(c.a, 0.001); return; }
    if (m == 5) d = abs(d + 1.5) - 1.5;
    o.a *= clamp(0.5 - d / w, 0.0, 1.0);
    if (m == 4) { float y = uv.y / k.y; o.rgb = mix(o.rgb, vec3(1), 0.34 * smoothstep(0.05, -1.0, y)); o.rgb *= 1.0 - 0.10 * smoothstep(0.2, 1.0, y); }
}
