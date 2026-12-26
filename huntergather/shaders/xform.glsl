layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in vec2 aUv; layout(location = 3) in vec4 aC; layout(location = 4) in uvec4 aM;   // aM: texture, mapping (0 uv, 1 from three sides, 2 leaf card), gloss, how much sky it sees
#include "push.glsl"
vec3 local() {
    vec3 p = aP; if (pc.k.z != 0.0 && pc.k.w < 99.0 && abs(p.x) > 0.055) { float a = pc.k.z * sign(p.x), c = cos(a), s = sin(a); p = vec3(p.x * c - (p.y - 0.06) * s, p.x * s + (p.y - 0.06) * c + 0.06, p.z); }   // wings
    return p;
}
// Plants: pc.size.w which sort (enum Soft in src\soft.inc, which holds the same sums for the fruit in the trees), pc.skin the spring: bend x and z, squash, height. d: from the foot of the plant
vec3 softly(vec3 d, vec3 foot, float time) {
    int kind = int(pc.size.w + 0.5); vec2 bend = uintBitsToFloat(pc.skin.xy); float sq = uintBitsToFloat(pc.skin.z), H = uintBitsToFloat(pc.skin.w), t = time, ph = foot.x * 0.9 + foot.z * 0.7, y = clamp(d.y / H, 0.0, 1.2), wind = 0.25 + min(u.wx.w, 1.5);
    float fy = 1.0 - sq; d.y *= fy; d.xz *= mix(1.0, inversesqrt(max(fy, 0.3)), kind == 3 ? smoothstep(0.15, 0.5, y) : 1.0);      // lower means wider: it always stays the same amount of plant
    if (kind == 5) { d.y += 0.012 * sin(t * 1.3 + ph); float a = 0.12 * sin(t * 0.4 + ph); d.xz = vec2(d.x * cos(a) - d.z * sin(a), d.x * sin(a) + d.z * cos(a)) + vec2(sin(t * 0.5 + ph), cos(t * 0.37 + ph)) * 0.05; return d; }
    float amp = kind == 1 ? 0.13 : kind == 2 ? 0.035 : 0.016, k = kind == 3 ? smoothstep(0.1, 1.0, y) * y : y * sqrt(y), gust = 0.55 + 0.45 * sin(dot(foot.xz, vec2(0.42, 0.25)) - t * (1.2 + u.wx.w));
    if (kind == 4) bend += vec2(sin(t * 0.85 - y * 3.6 + ph), cos(t * 0.7 - y * 3.0 + ph * 1.3)) * 0.15; else bend += (vec2(0.86, 0.5) * gust + vec2(sin(t * 1.9 + ph), cos(t * 1.6 + ph * 1.3)) * 0.55) * amp * wind;
    d.xz += bend * H * k; d.y -= 0.42 * min(dot(bend, bend), 1.2) * H * k * y; return d;
}
vec3 place(vec3 p, float time) {
    vec3 w = vec3(dot(pc.r0, vec4(p, 1)), dot(pc.r1, vec4(p, 1)), dot(pc.r2, vec4(p, 1)));
    if (pc.size.w > 0.5 && pc.size.w < 5.5) { vec3 foot = vec3(pc.r0.w, pc.r1.w, pc.r2.w); w = foot + softly(w - foot, foot, time); }
    if (aM.y == 2u) { float t = time * 1.6 + w.x * 0.7 + w.z * 0.5; w += vec3(sin(t), 0.4 * sin(t * 1.7 + w.y * 3.0), cos(t * 0.8)) * (0.014 + 0.022 * u.wx.w); }
    if (pc.k.y != 0.0 && pc.k.w < 99.0 && pc.k.w > -99.0) w.xz += vec2(sin(time * 34.0), cos(time * 29.0) * 0.6) * pc.k.y * p.y * (pc.size.w > 0.5 ? 0.012 : 0.03); return w;
}
