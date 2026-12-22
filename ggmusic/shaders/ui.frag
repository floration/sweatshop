#version 450
// Everything is chunky pixels. The window and the canvas are flat quads; the round things (the band, the bomb, confetti) are
// signed-distance shapes evaluated once per pixel block, cut hard, shaded in three dithered tones with a dark outline.
// prm.x: 0 flat, 2 blob, 3 ring, 4 dithered light, 5 the show's backdrop, 8 stick, 11 a square of shader paint.
// res = window w, h, time, ui scale. sun.x = pixel block in real pixels. skyTop / skyBot = the backdrop's two colours.
layout(push_constant) uniform P { vec4 res; vec4 skyTop; vec4 skyBot; vec4 sun; } p;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 col;
layout(location = 2) flat in vec4 col2;
layout(location = 3) flat in vec4 prm;
layout(location = 4) in vec2 px;
layout(location = 0) out vec4 o;

float sdRBox(vec2 q, vec2 b, float r) { vec2 d = abs(q) - b + r; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - r; }
float hash(vec2 q) { return fract(sin(dot(q, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 x) {
    vec2 i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
vec3 hsv2rgb(vec3 c) { vec3 q = abs(fract(c.xxx + vec3(0.0, 2.0 / 3.0, 1.0 / 3.0)) * 6.0 - 3.0); return c.z * mix(vec3(1.0), clamp(q - 1.0, 0.0, 1.0), c.y); }
float bayer(vec2 c) {
    ivec2 i = ivec2(mod(c, 4.0));
    const int M[16] = int[16](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5);
    return (float(M[i.y * 4 + i.x]) + 0.5) / 16.0;
}
// the shader paints; q is in interface pixels
vec3 paintCol(int id, vec3 base, vec2 q) {
    float T = p.res.z;
    if (id == 1) return hsv2rgb(vec3(floor(fract(q.x * 0.008 + q.y * 0.012 - T * 0.4) * 12.0) / 12.0, 0.85, 1.0));
    if (id == 2) {
        float f = vnoise(q * vec2(0.16, 0.1) + vec2(0.0, T * 5.0)) * 0.7 + vnoise(q * 0.31 + vec2(T, T * 8.0)) * 0.3;
        return f < 0.3 ? vec3(0.45, 0.02, 0.0) : f < 0.45 ? vec3(0.85, 0.12, 0.0) : f < 0.6 ? vec3(1.0, 0.5, 0.0) : f < 0.75 ? vec3(1.0, 0.85, 0.15) : vec3(1.0, 1.0, 0.75);
    }
    if (id == 3) { float v = sin(q.x * 0.09 + T * 2.0) + sin(q.y * 0.11 + T * 1.3) + sin((q.x + q.y) * 0.07 + T * 1.7); return mix(base, 0.5 + 0.5 * cos(floor(v * 3.0) * 0.7 + vec3(0.0, 2.0, 4.0)), 0.65); }
    if (id == 4) { float h = hash(floor(q / 2.0)); float tw = step(0.93, h) * step(0.4, sin(T * 6.0 + h * 900.0)); return mix(base, vec3(1.0), tw); }
    if (id == 5) { float v = fract(q.y * 0.045 + q.x * 0.01 - T * 0.25); return mix(v < 0.45 ? mix(vec3(0.95), vec3(0.45, 0.5, 0.6), v / 0.45) : v < 0.52 ? vec3(0.12, 0.12, 0.2) : mix(vec3(0.35, 0.38, 0.5), vec3(1.0), (v - 0.52) / 0.48), base, 0.25); }
    if (id == 6) { float b = hash(floor(q / 5.0) + floor(T * 5.0) * 7.0); return hsv2rgb(vec3(b * 3.7, 0.8, 0.45 + 0.55 * step(0.35, b))); }
    if (id == 7) return fract((q.x + q.y) * 0.08 - T * 0.7) < 0.5 ? base : mix(base, vec3(1.0), 0.88);
    return base;
}

void main() {
    int t = int(prm.x + 0.5);
    if (t == 0) { o = vec4(col.rgb * col.a, col.a); return; }
    float B = max(1.0, p.sun.x);
    vec2 cell = floor(gl_FragCoord.xy / B), mid = (cell + 0.5) * B - gl_FragCoord.xy;
    float by = bayer(cell);
    if (t == 11) {
        float s = p.res.w; vec2 q = floor(px / s);
        o = vec4(paintCol(int(prm.y + 0.5), col.rgb, q) * col.a, col.a); return;
    }
    if (t == 5) {
        // two colours, a slow swirl of dithered checker waves, and a floor-to-ceiling curtain down each side
        vec2 q = (cell + 0.5) * B / p.res.w; float T = p.res.z, w = p.res.x / p.res.w;
        float v = 0.5 + 0.25 * sin(q.x * 0.013 + T * 0.6) + 0.25 * sin(q.y * 0.021 - T * 0.4 + sin(q.x * 0.009) * 2.0);
        vec3 c = v + p.sun.y * 0.35 > by ? p.skyTop.rgb : p.skyBot.rgb;
        float e = min(q.x, w - q.x), edge = 74.0 + 14.0 * sin(q.y * 0.012 + T * 0.7);
        if (e < edge) { float f = 0.5 + 0.5 * sin(e * 0.32 + sin(q.y * 0.02 + T) * 1.2); c = f > by ? vec3(0.8, 0.05, 0.12) : vec3(0.42, 0.0, 0.08); if (e > edge - 5.0) c = vec3(1.0, 0.8, 0.1); }
        o = vec4(c, 1.0); return;
    }
    // the shapes below are sampled at the middle of their pixel block
    vec2 dx = dFdx(uv), dy = dFdy(uv), q = uv + dx * mid.x + dy * mid.y;
    vec2 hs = 1.0 / vec2(length(vec2(dx.x, dy.x)), length(vec2(dx.y, dy.y)));
    if (t == 2) {
        float r = length(q); if (r > 1.0 || col.a < by) discard;
        float d = (1.0 - r) * max(r, 1e-3) / length(q / hs);
        float small = min(hs.x, hs.y);
        // light from the top left of the screen, whichever way the blob is turned
        vec2 ux = normalize(vec2(dx.x, dy.x)), uy = normalize(vec2(dx.y, dy.y));
        vec2 scr = ux * q.x + uy * q.y;
        float l = dot(scr, vec2(-0.6, -0.8)) + (by - 0.5) * 0.22;
        vec3 base = prm.z > 0.5 ? paintCol(int(prm.z + 0.5), col.rgb, floor((cell * B) / p.res.w)) : col.rgb;
        vec3 c = base;
        if (small > B * 3.0) { if (l < -0.38) c = base * 0.68; else if (l > 0.66) c = mix(base, vec3(1.0), 0.55); }
        c = mix(c, col2.rgb, prm.y * 0.6);
        if (small > B * 3.0 && d < B) c = col.rgb * 0.16;
        o = vec4(c, 1.0); return;
    }
    if (t == 3) {
        float r = length(q), d = min(1.0 - r, r - prm.y) * hs.x + max(0.0, B * 0.6 - (1.0 - prm.y) * hs.x * 0.5);
        if (d < 0.0 || col.a < by) discard;
        o = vec4(col.rgb, 1.0); return;
    }
    if (t == 4) {
        float r = length(q); if (r >= 1.0) discard;
        float a = col.a * (1.0 - r) * 1.3; if (a < by) discard;
        o = vec4(col.rgb, 1.0); return;
    }
    if (t == 8) {
        float d = sdRBox(q * prm.zw, prm.zw, prm.y) - max(0.0, B * 0.55 - prm.y);
        if (d > 0.0 || col.a < by) discard;
        o = vec4(col.rgb, 1.0); return;
    }
    o = vec4(1.0, 0.0, 1.0, 1.0);
}
