#version 450
#extension GL_GOOGLE_include_directive : require
// A twinkle: a small picture that always faces the camera, turns, and swaps between four frames
#include "common.glsl"
#include "push.glsl"
layout(location = 0) out vec2 vUv;
void main() { vec2 q = vec2(gl_VertexIndex == 1 || gl_VertexIndex > 3 ? 1 : -1, gl_VertexIndex == 2 || gl_VertexIndex == 3 || gl_VertexIndex == 5 ? 1 : -1); if (gl_VertexIndex == 4) q = vec2(1, -1); vUv = q; float a = pc.r1.w; q = vec2(q.x * cos(a) - q.y * sin(a), q.x * sin(a) + q.y * cos(a)) * pc.r0.w; vec3 v = pc.r0.xyz - u.cam.xyz; v -= normalize(v) * 0.12; gl_Position = u.vp * vec4(v + u.camR.xyz * q.x + u.camU.xyz * q.y, 1); }
