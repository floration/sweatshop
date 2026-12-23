#version 460
// develop.frag - last step of a capture: smoothing, sharpness, exposure, color, curves, grain.
#include "photo.glsl"
layout(binding = 26) uniform sampler2D src;
layout(binding = 23) uniform sampler2D glow;
layout(location = 0) out vec4 o;
uint pcg(uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }
float hash2(ivec2 p) { return float(pcg(uint(p.x) + pcg(uint(p.y)))) / 4294967295.0; }
float noise(vec2 p) { ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(hash2(i), hash2(i + ivec2(1, 0)), f.x), mix(hash2(i + ivec2(0, 1)), hash2(i + ivec2(1, 1)), f.x), f.y); }
vec3 encode(vec3 col) { col = clamp(col, 0.0, 1.0); return mix(col * 12.92, 1.055 * pow(col, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, col)); }
float curve(float x, int k) { x = clamp(x, 0.0, 1.0) * 255.0; const int i = int(min(x, 254.0)); return mix(ph.cu[i][k], ph.cu[i + 1][k], x - float(i)); }
vec2 S;
vec3 at(vec2 q, float l) { return sqrt(max(textureLod(src, q / S, l).rgb, vec3(0))); }
vec3 soft(vec2 p, float r, int n) { vec3 a = vec3(0); float w = 0.0; const float l = copyFor(r, n); for (int i = 0; i < n; i++) { const vec2 q = spiral(i, n); const float k = exp(-2.0 * dot(q, q)); a += k * at(p + q * r, l); w += k; } return a / w; }
void main() {
    const vec2 whole = gl_FragCoord.xy + pc.win.xy + pc.b.x, p = gl_FragCoord.xy + pc.b.x, f = whole / pc.win.zw * 2.0 - 1.0; const float W = pc.win.z; S = vec2(textureSize(src, 0));
    if (any(greaterThan(abs(f), vec2(1)))) { const float k = smoothstep(-1.2, 1.2, f.y), n = (hash2(ivec2(gl_FragCoord.xy)) - 0.5) * 0.024; o = vec4(mix(vec3(0.80, 0.79, 0.87), vec3(0.94, 0.86, 0.83), k) + n, 1); return; } // beside the picture
    const vec3 g0 = sqrt(max(texelFetch(src, ivec2(p), 0).rgb, vec3(0))); vec3 g = g0;
    // smoothing averages only what looks alike, so edges stay
    if (ph.dev.w > 0.0) { const float r = ph.rad.z * W, l = copyFor(r, 64) * 0.7, k = 0.5 / pow(0.02 + 0.09 * ph.dev.w, 2.0); vec3 a = g0; float w = 1.0; if (r > 0.4) for (int i = 0; i < 64; i++) { const vec2 q = spiral(i, 64); const vec3 c = at(p + q * r, l), d = c - g0; const float v = exp(-dot(q, q) * 1.2 - dot(d, d) * k); a += v * c; w += v; } g = mix(g0, a / w, min(ph.dev.w * 1.6, 1.0)); }
    if (ph.dev.y > 0.0) { const vec3 d = g0 - soft(p, max(ph.rad.x * W, 0.7), 24); g += clamp(ph.dev.y * dot(d, vec3(0.3, 0.6, 0.1)), -0.22, 0.22); }
    if (ph.dev.z != 0.0) { const vec3 d = g0 - soft(p, ph.rad.y * W, 48); g += ph.dev.z * clamp(dot(d, vec3(0.3, 0.6, 0.1)), -0.2, 0.2) * 1.3; }
    vec3 c = max(g, vec3(0)); c *= c; if (ph.opt.z > 0.0) c += ph.opt.z * textureLod(glow, whole / pc.win.zw, 0.0).rgb;
    const float r2 = dot(f, f) * 0.5, v = 1.0 / (1.0 + 0.9 * ph.opt.y * r2); c *= ph.wb.rgb * ph.dev.x * v * v;
    c = encode(c); const float y = dot(c, vec3(0.2126, 0.7152, 0.0722)); c = clamp(mix(vec3(y), c, ph.wb.w), 0.0, 1.0); c = vec3(curve(c.r, 0), curve(c.g, 1), curve(c.b, 2));
    if (ph.opt.w > 0.0) { const vec2 q = whole / W * 1500.0; const float n = noise(q) + noise(q * 2.1 + 31.0) * 0.7 - 0.85; c += n * ph.opt.w * 0.22 * (0.35 + 0.65 * 4.0 * y * (1.0 - y)); }
    o = vec4(c + (hash2(ivec2(whole)) - 0.5) / 255.0, 1);
}
