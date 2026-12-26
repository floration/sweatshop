#version 450
#extension GL_GOOGLE_include_directive : require
// The net of points of the puddles, moved up and down by the waves
#include "common.glsl"
#include "swamp.glsl"
layout(location = 0) in vec4 aAt; layout(location = 1) in vec4 aB; layout(location = 2) in vec4 aC;      // x, the ground below, z
layout(location = 0) out vec3 vP; layout(location = 1) out float vDeep;
void main() { vec2 g; float lv = u.pool[2].y, h = swampWave(aAt.xz, lv - aAt.y, g); vP = vec3(aAt.x, lv + h, aAt.z); vDeep = vP.y - aAt.y; gl_Position = u.vp * vec4(vP - u.cam.xyz, 1); }
