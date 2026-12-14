#version 450
// World vertex shader. Vertices arrive already in world space (the CPU transforms the car parts every frame).
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNrm;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inCol;
layout(location = 4) in vec4 inExt;   // x: mode (see world.frag)
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 sun; vec4 fog; vec4 sky; } pc;
layout(location = 0) out vec3 wp;
layout(location = 1) out vec3 nrm;
layout(location = 2) out vec2 uv;
layout(location = 3) out vec4 col;
layout(location = 4) flat out vec4 ext;
void main() {
    gl_Position = pc.vp * vec4(inPos, 1.0);
    wp = inPos; nrm = inNrm; uv = inUV; col = inCol; ext = inExt;
}
