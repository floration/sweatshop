#version 460
#include "common.glsl"
layout(location = 0) in vec3 p; layout(location = 1) in vec4 n; layout(location = 2) in vec2 t; layout(location = 3) in vec4 c;
layout(location = 0) out vec3 wp; layout(location = 1) out vec3 N; layout(location = 2) out vec2 uv; layout(location = 3) out vec3 col;
void main() {
    Inst q = I[gl_InstanceIndex]; wp = instPos(q, p); if (q.a.w > 0) wp = sway(q, wp, p.y);
    float s = S.cam.w; vec3 ph = wp * 0.9; wp += vec3(sin(s * 2.3 + ph.x + ph.y), 0.6 * sin(s * 2.9 + ph.z), sin(s * 1.9 + ph.z)) * (c.a * S.wind.z * 0.035 * q.b.w);
    N = instNrm(q, n.xyz); uv = t; col = c.rgb * q.b.xyz; gl_Position = S.vp * vec4(wp, 1);
}
