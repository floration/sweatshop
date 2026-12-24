// Shared by sky.frag and world.frag: this frame's light, and the look-up into the sky UniverseBox computed (src/skybake.cpp).
// Mirrors struct Env in src/engine.h.
#define MAXL 48
layout(set = 0, binding = 2, std140) uniform G {
    vec4 camR, camU, camF;     // camera axes; w of R and U: tangent of half the field of view
    vec4 sun;                  // direction, w: elevation in degrees
    vec4 sunCol;               // the disc's colour, w: aurora strength
    vec4 key;                  // direction of whatever lights the snow (sun, or the moon at night)
    vec4 keyCol;               // w: clouds
    vec4 amb;                  // light from the whole sky, w: how much it is night (0..1)
    vec4 moon;                 // direction, w: strength
    vec4 night;                // the faint glow of a dark sky, w: how visible the stars are
    vec4 aur;                  // light the aurora throws on the snow, w: headlamp strength
    vec4 misc;                 // time, how far the stars have turned, number of lights, the ranges fading in once they're surveyed (0..1)
    vec4 lp[MAXL];             // point lights: position from the eye, radius
    vec4 lc[MAXL];             // colour
    vec4 cave[4];              // the nearest ice caves: where each begins and ends down the slope (from the eye), the middle of its hall, w: how far daylight spreads from there (0: no cave)
    vec4 heat;                 // for each of those: 0 ice, under 0 a lava cave, over 0 a stretch of one that fades out this far from its middle
    vec4 volc;                 // the volcano: how hard it is erupting, how far down the lava is, the size of its cloud (0..1), a seed
} g;
layout(set = 0, binding = 3) uniform sampler2DArray lut;
const float PI = 3.14159265;

vec3 skyLut(vec3 d, float minEl) {
    float el = max(asin(clamp(d.y, -1.0, 1.0)), minEl);
    vec2 h = normalize(d.xz + vec2(1e-5, 0.0)), s = normalize(g.sun.xz);
    float az = acos(clamp(dot(h, s), -1.0, 1.0));
    const vec2 N = vec2(64.0, 48.0);
    vec2 uv = (vec2(sqrt(az / PI), sqrt(el / (PI * 0.5))) * (N - 1.0) + 0.5) / N;
    float L = clamp((g.sun.w + 20.0) / 2.0, 0.0, 40.0), l0 = floor(L);
    vec3 c = mix(textureLod(lut, vec3(uv, l0), 0.0).rgb, textureLod(lut, vec3(uv, min(l0 + 1.0, 40.0)), 0.0).rgb, L - l0);
    return c + g.night.rgb * (1.0 + 0.8 * exp(-el * 5.0));
}
// the haze down in the valley: the low sky's colour, calmed down by all the shaded snow it hangs over
vec3 hazeCol(vec3 d) {
    vec3 c = skyLut(d, 0.11); float l = dot(c, vec3(0.3, 0.55, 0.15)); c = mix(vec3(l), c, 0.62);
    vec3 snow = g.amb.rgb * 1.05; float s = dot(snow, vec3(0.3, 0.55, 0.15)); c *= min(1.0, (s * 1.25 + 0.03) / max(l, 1e-3));   // never brighter than snow would be
    return mix(c, snow, 0.35) + g.aur.rgb * 0.22;
}
// a whiteout (key.w) or the smoke of a wildfire (camF.w) hanging over everything, 0..1 each
vec3 veil(vec3 c, float k) {
    vec3 snow = g.amb.rgb * 1.08 + g.keyCol.rgb * 0.5, smoke = vec3(0.46, 0.31, 0.21) * (0.35 + 0.75 * g.amb.r) + vec3(0.14, 0.045, 0.01);
    c = mix(c, smoke, clamp(g.camF.w * k, 0.0, 0.92)); return mix(c, snow, clamp(g.key.w * k, 0.0, 0.97));
}
float hash12(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash12(i), hash12(i + vec2(1, 0)), f.x), mix(hash12(i + vec2(0, 1)), hash12(i + vec2(1, 1)), f.x), f.y);
}
// bright colours level off below white instead of burning out, and keep their hue
vec3 soft(vec3 c, float from, float room) { float m = max(c.r, max(c.g, c.b)); return m <= from ? c : c * ((from + room * (1.0 - exp(-(m - from) / room))) / m); }
