#version 450
// World: positions are in metres, colours are lit on the CPU. Alpha of the vertex colour scales the fog (0 = sky, never fogged).
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inUVL;
layout(location = 2) in vec4 inCol;
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 cam; vec4 extra; } pc;
layout(location = 0) out vec2 uv;
layout(location = 1) flat out float layer;
layout(location = 2) out vec4 col;
layout(location = 3) out float dist;
void main() {
    gl_Position = pc.vp * vec4(inPos, 1.0);
    uv = inUVL.xy;
    layer = inUVL.z;
    col = inCol;
    dist = length(inPos - pc.cam.xyz);
}
