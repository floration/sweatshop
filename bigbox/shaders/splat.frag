#version 460
layout(location = 0) in vec2 q; layout(location = 1) flat in vec4 k; layout(location = 2) flat in vec4 a; layout(location = 3) flat in vec4 b;
layout(location = 0) out vec4 o0; layout(location = 1) out vec4 o1; layout(location = 2) out vec4 o2;
void main() { float r = dot(q, q); if (r >= 1.0) discard; float w = (1.0 - r) * (1.0 - r) * k.w * 0.141; o0 = vec4(k.rgb * w, w); o1 = a * w; o2 = b * w; }
