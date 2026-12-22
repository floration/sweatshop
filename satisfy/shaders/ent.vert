#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;   // camera-relative
layout(location = 1) in vec2 uv;
layout(location = 2) in uint tag;   // texture layer, bit 15 = glows, bit 14 = view model
layout(location = 3) in vec4 color;
layout(location = 4) in vec4 nrm;
layout(location = 0) out vec3 vRel; layout(location = 1) out vec2 vUv; layout(location = 2) flat out uint vTag; layout(location = 3) out vec4 vCol; layout(location = 4) out vec3 vN;
void main() { vRel = pos; vUv = uv; vTag = tag; vCol = color; vN = nrm.xyz; gl_Position = u.vp * vec4(pos, 1); if ((tag & 0x4000u) != 0u) gl_Position.z *= 0.08; }
