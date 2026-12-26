#version 450
// Blurs what is out of focus, at half size. How much each spot wants to be blurred was written next to its color (coc, 0 to 1).
// Colors are carried multiplied by it: what is in focus weighs nothing, so the puzzle never smears into what lies behind it.
layout(set = 0, binding = 4) uniform sampler2D scene;
layout(set = 0, binding = 7) uniform sampler2D coc;
layout(set = 0, binding = 8) uniform sampler2D half_;
layout(push_constant) uniform PC { vec4 a, b; } pc; // a: which pass, how far a full blur reaches across and down
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    if (pc.a.x < 0.5) { vec2 px = 1.0 / vec2(textureSize(scene, 0)); vec4 s = vec4(0.0); for (int i = 0; i < 4; i++) { vec2 q = uv + (vec2(i & 1, i >> 1) - 0.5) * px; float k = texture(coc, q).r; s += vec4(min(texture(scene, q).rgb, vec3(5.0)) * k, k); } o = s * 0.25; return; }
    vec4 m = texture(half_, uv); float R = max(m.a, 0.3); vec4 s = m + vec4(0.0, 0.0, 0.0, 1e-4); const int N = 44;
    for (int i = 0; i < N; i++) { float r = sqrt((float(i) + 0.5) / float(N)) * R, t = float(i) * 2.399963; vec4 c = texture(half_, uv + vec2(cos(t), sin(t)) * r * pc.a.yz); s += c * smoothstep(r - 0.2, r + 0.05, c.a); }
    o = vec4(s.rgb / s.a, 1.0);
}
