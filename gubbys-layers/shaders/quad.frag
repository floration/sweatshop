#version 450
// Everything on screen goes through here. Colors come out multiplied by their alpha.
layout(set = 0, binding = 0) uniform sampler2D atlas;
layout(set = 0, binding = 1) uniform sampler2D font;
layout(set = 0, binding = 2) uniform sampler2D prints;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 c;
layout(location = 2) in vec4 p;   // x: 0 clay box, 1 letter, 2 picture, 3 soft spot, 4 backdrop, 5 soft box, 6 flat box. Boxes: half size, corner radius
layout(location = 3) in vec2 e;   // clay box: seed, how far pressed in. picture: whitening, hue turn. letter: size
layout(location = 0) out vec4 o;
layout(push_constant) uniform PC { vec4 s; } pc;

float hash(vec2 q) { vec3 a = fract(vec3(q.xyx) * 0.1031); a += dot(a, a.yzx + 33.33); return fract((a.x + a.y) * a.z); }
float vn(vec2 q) { vec2 i = floor(q), f = fract(q); f = f * f * (3.0 - 2.0 * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 q) { return vn(q) * 0.55 + vn(q * 2.1 + 7.3) * 0.28 + vn(q * 4.3 + 1.7) * 0.17; }
float rbox(vec2 q, vec2 h, float r) { vec2 d = abs(q) - h + r; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - r; }
vec3 hue(vec3 k, float a) { const vec3 n = vec3(0.57735); float s = sin(a), t = cos(a); return max(k * t + cross(n, k) * s + n * dot(n, k) * (1.0 - t), 0.0); }

float height(vec2 q) {      // a slab of clay pressed flat by hand: soft edge, thumb dents, and the fingerprint map of tools/fingerprints.py, another piece of it on every slab
    vec2 z = q + e.x * vec2(37.1, 17.7); vec2 w = (vec2(vn(z * 0.045), vn(z * 0.045 + 9.1)) - 0.5) * 3.6; float d = -rbox(q + w, p.yz - 1.5, p.w), b = clamp(d / 7.0, 0.0, 1.0);
    float h = sqrt(max(b * (2.0 - b), 0.0)) * 5.0; h += (fbm(z * 0.05) - 0.5) * 3.0; float t = e.x * 2.4; h += textureLod(prints, (mat2(cos(t), sin(t), -sin(t), cos(t)) * z) / 430.0, max(log2(1024.0 / 430.0 / pc.s.w) - 0.35, 0.0)).r * 2.6; return h;
}
void main() {
    if (p.x < 0.5) {
        vec2 z = uv + e.x * vec2(37.1, 17.7), w = (vec2(vn(z * 0.045), vn(z * 0.045 + 9.1)) - 0.5) * 3.6; float d = rbox(uv + w, p.yz - 1.5, p.w), a = clamp(0.5 - d / max(fwidth(d), 1e-3), 0.0, 1.0); if (a <= 0.0) { o = vec4(0); return; }
        const float k = 0.7; float h = height(uv); vec2 g = vec2(height(uv + vec2(k, 0)) - h, height(uv + vec2(0, k)) - h) / k; vec3 n = normalize(vec3(-g * mix(0.75, -0.45, e.y), 1.0)), L = normalize(vec3(-0.45, -0.65, 0.75)); float df = max(dot(n, L), 0.0);
        vec3 k3 = c.rgb * (0.93 + 0.14 * fbm(z * 0.02 + 3.0)); vec3 r = k3 * (0.42 + 0.80 * df) + k3 * k3 * 0.10; r += pow(max(dot(n, normalize(L + vec3(0, 0, 1))), 0.0), 38.0) * 0.16 * (1.0 - e.y); r *= 1.0 - 0.16 * e.y; o = vec4(min(r, 1.0), 1.0) * a * c.a;
    } else if (p.x < 1.5) {
        float v = texture(font, uv).r, d = (v - 0.5) * 4.4, f = max(fwidth(d), 1e-4), a = clamp(0.5 + (d + 0.04) / f, 0.0, 1.0); vec3 r = c.rgb;
        if (e.x > 15.0) { vec2 g = vec2(dFdx(d), dFdy(d)) / f * 1.35; float in_ = clamp(1.0 - d / 1.0, 0.0, 1.0); vec3 n = normalize(vec3(-g * in_, 0.75)), L = normalize(vec3(-0.45, -0.65, 0.75)); r = r * (0.52 + 0.62 * max(dot(n, L), 0.0)) + pow(max(dot(n, normalize(L + vec3(0, 0, 1))), 0.0), 30.0) * 0.20; }
        o = vec4(min(r, 1.0), 1.0) * a * c.a;
    } else if (p.x < 2.5) { vec4 t = texture(atlas, uv); vec3 r = abs(e.y) > 0.001 ? hue(t.rgb, e.y) : t.rgb; r *= c.rgb; r = mix(r, vec3(t.a), e.x); o = vec4(min(r, vec3(t.a)), t.a) * c.a; }
    else if (p.x < 3.5) { float a = smoothstep(1.0, 0.25, length(uv)); o = vec4(c.rgb, 1.0) * a * a * c.a; }
    else if (p.x < 4.5) { vec2 q = uv; float fl = smoothstep(0.60, 0.98, q.y); vec3 r = mix(c.rgb * (1.02 - 0.10 * q.y), c.rgb * 1.13 + 0.03, fl); vec2 m = (q - vec2(0.36, 0.42)) * vec2(1.25, 1.0); r *= 1.06 - 0.30 * dot(m, m); r *= 0.985 + 0.03 * fbm(gl_FragCoord.xy / pc.s.w * 0.35); o = vec4(min(r, 1.0) + (hash(gl_FragCoord.xy) - 0.5) / 255.0, 1.0); }
    else if (p.x < 5.5) { float d = rbox(uv, p.yz, p.w), a = smoothstep(e.x, -e.x, d); o = vec4(c.rgb, 1.0) * a * c.a; }
    else { float d = rbox(uv, p.yz, p.w); o = vec4(c.rgb, 1.0) * clamp(0.5 - d / max(fwidth(d), 1e-3), 0.0, 1.0) * c.a; }
}
