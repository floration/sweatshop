#version 450
#include "heavens.glsl"
#include "compass.glsl"
#include "stone.glsl"
layout(set = 0, binding = 4) uniform sampler2D icons; layout(set = 0, binding = 5) uniform sampler2D font; layout(set = 0, binding = 9) uniform sampler2DArray photos; layout(set = 0, binding = 10) uniform sampler2DArray kinds;
layout(location = 0) in vec2 uv; layout(location = 1) in vec4 c; layout(location = 2) in vec4 k;   // k: half width, half height, corner radius, kind (0 box, 1 letter, 2 picture, 3 soft shadow, 4 box with a sheen, 5 ring, 6 photo, 7 something in the sky, 8 around a round window, 9 a star, 10 a finished picture of the sky, 11 a picture of a find that came in a family, 12 the compass)
layout(location = 0) out vec4 o;
float box(vec2 p, vec2 b, float r) { vec2 q = abs(p) - b + r; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r; }
void main() {
    int m = int(k.w + 0.5); o = c;
    if (m == 12) { if (min(c.r, min(c.g, c.b)) < 0.999) rimColor = pow(c.rgb, vec3(2.2)); vec4 q = compass(uv, k.x, k.y, k.z); o = vec4(q.rgb, q.a * c.a); return; }
    if (m == 13) { vec4 q = riverStone(uv, k.x, k.y); o = vec4(q.rgb, q.a * c.a); return; }   // a stone to throw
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
