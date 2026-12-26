#version 450
// Rain and snow: six curtains at different distances. The depth test hides them behind whatever stands in front.
layout(location = 0) out vec2 q; layout(location = 1) flat out float dist; layout(location = 2) flat out float layer;
const float D[6] = float[6](2.4, 3.8, 6.0, 9.5, 15.0, 24.0), ZN = 0.15, ZF = 1400.0;
void main() { int i = 5 - gl_InstanceIndex; dist = D[i]; layer = float(i); q = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2) * 2.0 - 1.0; gl_Position = vec4(q, ZF / (ZF - ZN) * (1.0 - ZN / dist), 1); }
