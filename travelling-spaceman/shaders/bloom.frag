#version 450
layout(set = 0, binding = 4) uniform sampler2D scene;
layout(set = 0, binding = 5) uniform sampler2D blA;
layout(set = 0, binding = 6) uniform sampler2D blB;
layout(push_constant) uniform PC { vec4 a, b; } pc;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    if (pc.a.x < 0.5) { vec2 px = 1.0 / vec2(textureSize(scene, 0)); vec3 s = vec3(0.0); for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { vec3 c = min(texture(scene, uv + (vec2(x, y) - 1.5) * px).rgb, vec3(6.0)); float l = max(c.r, max(c.g, c.b)); s += c * smoothstep(0.85, 1.6, l); } o = vec4(s / 16.0, 1.0); return; }
    vec3 s = vec3(0.0); float w = 0.0; vec2 d = pc.a.yz; for (int i = -12; i <= 12; i++) { float k = 0.72 * exp(-float(i * i) / 9.0) + 0.28 * exp(-float(i * i) / 70.0); vec2 q = uv + d * float(i); s += (pc.a.x < 1.5 ? texture(blA, q).rgb : texture(blB, q).rgb) * k; w += k; } o = vec4(s / w, 1.0);
}
