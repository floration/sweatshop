#version 460
#extension GL_EXT_buffer_reference : require
struct Light { vec4 p, c; };
struct Box { vec4 c, h; };
layout(buffer_reference, std430) readonly buffer Scene { vec4 fog; vec4 amb; ivec4 n; Light L[16]; Box B[64]; };
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 obj; vec4 misc; Scene S; vec2 res; } U;
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inUv;
layout(location = 2) in vec4 inCol;      // rgb, a = material
layout(location = 3) in vec4 inNrm;      // w = ambient occlusion
layout(location = 0) out vec3 vCol;
layout(location = 1) out vec2 vUv;
layout(location = 2) out vec3 vNrm;
layout(location = 3) out vec3 vWorld;
layout(location = 4) out float vAo;
layout(location = 5) flat out int vMat;
vec3 turn(vec3 v) {
    float c = cos(U.misc.z), s = sin(U.misc.z); v = vec3(v.x, v.y * c - v.z * s, v.y * s + v.z * c);
    c = cos(U.obj.w); s = sin(U.obj.w); return vec3(v.x * c - v.z * s, v.y, v.x * s + v.z * c);
}
void main() {
    vCol = pow(inCol.rgb, vec3(2.2)); vUv = inUv; vNrm = turn(inNrm.xyz); vAo = inNrm.w; vWorld = turn(inPos) + U.obj.xyz; vMat = int(inCol.a * 255.0 + 0.5);
    gl_Position = U.vp * vec4(vWorld, 1.0);
}
