#version 450
#include "heavens.glsl"
layout(set = 0, binding = 4) uniform sampler2D icons; layout(set = 0, binding = 5) uniform sampler2D font; layout(set = 0, binding = 9) uniform sampler2DArray photos; layout(set = 0, binding = 10) uniform sampler2DArray kinds;
layout(location = 0) in vec2 uv; layout(location = 1) in vec4 c; layout(location = 2) in vec4 k;   // k: half width, half height, corner radius, kind (0 box, 1 letter, 2 picture, 3 soft shadow, 4 box with a sheen, 5 ring, 6 photo, 7 something in the sky, 8 around a round window, 9 a star, 10 a finished picture of the sky, 11 a picture of a find that came in a family)
layout(location = 0) out vec4 o;
float box(vec2 p, vec2 b, float r) { vec2 q = abs(p) - b + r; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r; }
// The compass, an explorer's wrist compass: white case, leather strap, a star floating in water. Every part is a flat outline with a rounded edge, lit from the upper left. The case has the radius 1, y goes up
float cStrap(vec2 p) { p.y = abs(p.y) - 1.10; return box(vec2(p.x * (1.0 + 0.30 * p.y), p.y), vec2(0.50, 0.42), 0.13); }
float cCase(vec2 p) { p = abs(p); return pow(p.x * p.x * p.x + p.y * p.y * p.y, 1.0 / 3.0) - 0.98; }
float seg(vec2 p, vec2 a, vec2 b) { p -= a; b -= a; return length(p - b * clamp(dot(p, b) / dot(b, b), 0.0, 1.0)); }
float cStar(vec2 p, float north, float len, float w) { float L = p.y > abs(p.x) ? north : len; p = abs(p); if (p.x > p.y) p = p.yx; vec2 a = vec2(0, L), b = vec2(w); return seg(p, a, b) * sign(dot(p - a, vec2(L - w, w))) - 0.014; }
float cRose(vec2 p) { return cStar(p, 0.47, 0.40, 0.095); }
float cN(vec2 p) { p.y -= 0.605; return min(min(seg(p, vec2(-0.048, -0.055), vec2(-0.048, 0.055)), seg(p, vec2(0.048, -0.055), vec2(0.048, 0.055))), seg(p, vec2(-0.048, 0.055), vec2(0.048, -0.055))) - 0.018; }
float cHub(vec2 p) { return length(p) - 0.070; }
#define ROUNDED(name, f) vec3 name(vec2 p, float r) { const float e = 0.004; vec2 g = vec2(f(p + vec2(e, 0)) - f(p - vec2(e, 0)), f(p + vec2(0, e)) - f(p - vec2(0, e))); float t = clamp(1.0 + f(p) / r, 0.0, 1.0); return vec3(g / max(length(g), 1e-5) * t, sqrt(max(1.0 - t * t, 0.0))); }
ROUNDED(nStrap, cStrap) ROUNDED(nCase, cCase) ROUNDED(nRose, cRose) ROUNDED(nHub, cHub)
vec3 toy(vec3 alb, vec3 n) { const vec3 L = normalize(vec3(-0.42, 0.62, 0.66)), H = normalize(L + vec3(0, 0, 1)); float d = dot(n, L); return alb * (0.70 + 0.38 * smoothstep(-0.5, 1.0, d)) + vec3(1.0, 0.99, 0.96) * (0.50 * pow(max(dot(n, H), 0.0), 60.0) * step(n.z, 0.995) + 0.10 * pow(1.0 - n.z, 2.0) * max(-n.y, 0.0)); }
vec2 turned(vec2 p, float a) { float x = cos(a), y = sin(a); return vec2(p.x * x - p.y * y, p.x * y + p.y * x); }      // a the other way round: that much clockwise is taken back
vec4 compass(vec2 p, float needle, float swing) {
    const vec2 S = vec2(0.035, -0.060); p = turned(p, swing); float w = max(fwidth(p.x), fwidth(p.y)); vec2 q = turned(p, needle - swing);
    #define IN(d) clamp(0.5 - (d) / w, 0.0, 1.0)
    const vec3 white = vec3(0.965, 0.980, 0.990), sky = vec3(0.25, 0.68, 0.90), red = vec3(0.90, 0.30, 0.25), cream = vec3(1.0, 0.965, 0.87), gold = vec3(0.95, 0.70, 0.22), leather = vec3(0.70, 0.42, 0.23), deep = vec3(0.03, 0.22, 0.36);
    // the strap with its seams, then the white case
    float l = length(p), a = IN(cStrap(p)); vec3 o_ = toy(leather, nStrap(p, 0.11)); vec2 st = vec2(abs(p.x) * (1.0 + 0.30 * (abs(p.y) - 1.10)) - 0.40, fract(abs(p.y) * 7.5) - 0.5); o_ = mix(o_, cream * 0.95, 0.85 * IN(box(st / vec2(1, 7.5), vec2(0.016, 0.042), 0.016))); o_ *= 1.0 - 0.45 * smoothstep(0.16, 0.0, cCase(p));
    float body = IN(cCase(p)); o_ = mix(o_, toy(white, nCase(p, 0.20)), body); a = max(a, body);
    o_ = mix(o_, sky * (1.06 - 0.12 * smoothstep(-0.8, 0.8, -p.y)), IN(abs(l - 0.765) - 0.034));      // the blue ring, like the one around the tool in hand
    o_ = mix(o_, gold, IN(max(abs(p.x) - (0.925 - p.y) * 0.62, 0.825 - p.y)));      // which way one looks
    // a bowl of water with the star floating in it
    vec3 dial = mix(vec3(0.10, 0.48, 0.66), vec3(0.36, 0.78, 0.88), smoothstep(0.75, -0.75, p.y + p.x * 0.3)); dial = mix(dial, deep, 0.50 * smoothstep(0.20, 0.0, 0.735 - length(p - S * 1.5)));
    vec2 dg = turned(q, 0.7853982); dial = mix(dial, vec3(0.72, 0.93, 0.96), 0.75 * IN(cStar(dg, 0.33, 0.33, 0.07))); vec2 qd = abs(q); dial = mix(dial, vec3(0.85, 0.97, 0.98), 0.9 * IN(length(q.y > 0.0 && qd.y > qd.x ? vec2(1) : (qd.x > qd.y ? qd : qd.yx) - vec2(0.60, 0)) - 0.030));
    dial = mix(dial, deep, 0.50 * smoothstep(0.08, -0.05, cRose(turned(p - S, needle - swing)))); dial = mix(dial, vec3(1), IN(cN(q)));
    vec3 n = nRose(q, 0.035); n.xy = turned(n.xy, swing - needle); float side = clamp(0.5 + 0.5 * sin(4.0 * atan(q.y, q.x)) * l / w * 0.5, 0.0, 1.0); dial = mix(dial, toy((q.y > qd.x ? red : cream) * mix(0.80, 1.03, side), n), IN(cRose(q)));
    dial = mix(dial, toy(gold, nHub(p, 0.070)), IN(cHub(p)));
    vec2 bu = p - 0.60 * vec2(sin(0.75 + swing * 5.0), cos(0.75 + swing * 5.0)); float bl = length(bu) / 0.062; dial += (0.10 + 0.30 * smoothstep(0.55, 1.0, bl) + 0.7 * smoothstep(0.35, 0.10, length(bu / 0.062 - vec2(-0.35, 0.40)))) * IN(length(bu) - 0.062);      // an air bubble, always at the top
    dial += 0.13 * IN(l - 0.70) * smoothstep(0.0, 0.03, length(p - vec2(0.32, -0.46)) - 0.96);      // the glass
    o_ = mix(o_, dial, IN(l - 0.735));
    float sh = 0.34 * smoothstep(0.14, -0.14, min(cCase(p - vec2(0.02, -0.09)), cStrap(p - vec2(0.02, -0.07)))), all = a + sh * (1.0 - a); return vec4(mix(vec3(0.07, 0.19, 0.25), o_, a / max(all, 0.001)), all);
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
