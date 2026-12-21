#version 460
layout(set = 0, binding = 0) uniform sampler2D font; layout(location = 0) in vec2 uv; layout(location = 1) in vec4 col; layout(location = 0) out vec4 o;
void main() { float a = col.a; if (uv.x >= 0.0) { float s = texture(font, uv).r; a *= clamp((s - 0.5) / max(fwidth(s), 1e-4) + 0.5, 0.0, 1.0); } o = vec4(col.rgb * a, a); }
