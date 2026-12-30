#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 P; layout(location = 1) in vec3 N; layout(location = 2) in vec4 C; layout(location = 3) in uvec4 M;
layout(location = 4) in vec4 R0; layout(location = 5) in vec4 R1; layout(location = 6) in vec4 R2; layout(location = 7) in vec4 IC; layout(location = 8) in uint IK; layout(location = 9) in float IX;
layout(location = 10) in float IP; layout(location = 11) in vec2 T; layout(location = 12) in uvec4 B;
layout(location = 0) out vec3 wp; layout(location = 1) out vec3 wn; layout(location = 2) out vec4 col; layout(location = 3) out vec3 lp; layout(location = 4) flat out uvec4 mat; layout(location = 5) flat out vec2 org; layout(location = 6) flat out float ix;
// op, on: the point and the way it faces on the object itself, in the size it has in the world, so patterns stay on a thing that moves. bd: along and across a board
layout(location = 7) out vec3 op; layout(location = 8) out vec3 on; layout(location = 9) out vec3 bd;
void main() {
    vec4 h = vec4(P, 1); wp = vec3(dot(R0, h), dot(R1, h), dot(R2, h)); ix = IX; org = vec2(R0.w, R2.w);
    vec3 s = vec3(dot(vec3(R0.x, R1.x, R2.x), vec3(R0.x, R1.x, R2.x)), dot(vec3(R0.y, R1.y, R2.y), vec3(R0.y, R1.y, R2.y)), dot(vec3(R0.z, R1.z, R2.z), vec3(R0.z, R1.z, R2.z)));
    vec3 n = N / max(s, vec3(1e-9)); wn = vec3(dot(R0.xyz, n), dot(R1.xyz, n), dot(R2.xyz, n));
    col = C * (B.w == 9u ? vec4(1) : IC); lp = P; mat = M; if (IK > 0u) mat.z = IK; op = P * sqrt(s); on = N; bd = vec3(T * 8., IP);
    gl_Position = (flag == 1u ? views[view].svp : views[view].vp) * vec4(wp, 1);
}
