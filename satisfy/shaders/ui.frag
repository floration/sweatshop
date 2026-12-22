#version 460
layout(set = 0, binding = 4) uniform sampler2DArray tex;
layout(location = 0) in vec2 vUv; layout(location = 1) flat in uint vL; layout(location = 2) in vec4 vC;
layout(location = 0) out vec4 o;
void main() { o = textureLod(tex, vec3(vUv, float(vL)), 0.0) * vC; if (o.a < 0.004) discard; }
