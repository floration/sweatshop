#version 460
#include "common.glsl"
layout(location = 0) in vec3 p; layout(location = 1) in vec4 n; layout(location = 2) in vec2 t; layout(location = 3) in vec4 c;
layout(location = 0) out vec3 wp; layout(location = 1) out vec4 N; layout(location = 2) out vec2 uv; layout(location = 3) out vec4 col; layout(location = 4) out vec3 lp; layout(location = 5) flat out int id;
void main() {
    id = gl_InstanceIndex; Inst q = I[id]; wp = instPos(q, p); if (q.a.w > 0) wp = sway(q, wp, p.y);
    N = vec4(instNrm(q, n.xyz), n.w); uv = t; col = c; lp = t.y > 0.5 ? p : p * vec3(q.b.x, q.b.y, q.b.x);   // cut trees are already in meters
    gl_Position = S.vp * vec4(wp, 1);
}
