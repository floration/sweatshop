#version 450
// World: positions in metres. Colours are the bare surface; world.frag lights them for the time of day.
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inUV;
layout(location = 2) in vec4 inCol;
layout(location = 3) in uvec4 inKN;   // x: texture layer (low 4 bits) and kind (high 4 bits), yzw: normal
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 cam; vec4 extra; } pc;
layout(location = 0) out vec2 uv;
layout(location = 1) flat out uvec2 lk;
layout(location = 2) out vec4 col;
layout(location = 3) out vec3 rel;
layout(location = 4) out vec3 nrm;
void main() {
    gl_Position = pc.vp * vec4(inPos, 1.0);
    uv = inUV;
    lk = uvec2(inKN.x & 15u, inKN.x >> 4);
    col = inCol;
    rel = inPos - pc.cam.xyz;
    nrm = (vec3(inKN.yzw) - 127.0) / 127.0;
}
