#version 450
// Glow. 0: shrink the scene to a quarter, keeping only what shines (scene alpha). 1, 2: blur it sideways, then up and down.
// 3: lay it back over the scene, with shafts of light streaming away from the sun.
layout(set = 0, binding = 0) uniform sampler2D src;
layout(push_constant) uniform PC { vec4 p; vec4 sun; vec4 sunCol; } pc;   // p.x mode, p.y strength; sun: where it is on screen, z: how strong the shafts are
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    int m = int(pc.p.x + 0.5); vec3 c = vec3(0.0); vec2 px = 1.0 / vec2(textureSize(src, 0));
    if (m == 0) {
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { vec4 s = textureLod(src, uv + (vec2(x, y) - 1.5) * px, 0.0); c += s.rgb * s.a; }
        o = vec4(c / 16.0, 1.0); return;
    }
    if (m < 3) {
        vec2 dir = m == 1 ? vec2(px.x, 0.0) : vec2(0.0, px.y); float w = 0.0;
        for (int i = -9; i <= 9; i++) { float x = float(i), k = exp(-x * x / 9.0) + 0.22 * exp(-x * x / 60.0); c += textureLod(src, uv + dir * x, 0.0).rgb * k; w += k; }
        o = vec4(c / w, 1.0); return;
    }
    c = textureLod(src, uv, 0.0).rgb * pc.p.y;
    if (pc.sun.z > 0.01) {
        vec2 st = (pc.sun.xy - uv) / 26.0; float j = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453), w = 1.0; vec3 a = vec3(0.0);
        for (int i = 0; i < 26; i++) { vec2 q = uv + st * (float(i) + j); if (all(greaterThan(q, vec2(0.0))) && all(lessThan(q, vec2(1.0)))) a += textureLod(src, q, 0.0).rgb * w; w *= 0.965; }
        float r = length((uv - pc.sun.xy) * vec2(1.78, 1.0)); c += a / 26.0 * pc.sunCol.rgb * pc.sun.z * exp(-r * 1.3);
    }
    o = vec4(c, 0.0);
}
