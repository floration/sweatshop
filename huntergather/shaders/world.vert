#version 450
#include "common.glsl"
#include "xform.glsl"
layout(location = 0) out vec3 vP; layout(location = 1) out vec3 vN; layout(location = 2) out vec2 vUv; layout(location = 3) out vec4 vC; layout(location = 4) flat out uvec4 vM; layout(location = 5) out vec3 vL; layout(location = 6) out vec3 vLn; layout(location = 7) out float vAo; layout(location = 8) flat out vec4 vK;
void main() {
    vec3 l = local(), w = place(l, u.cam.w); float s = length(vec3(pc.r0.x, pc.r1.x, pc.r2.x)); vP = w; vN = vec3(dot(pc.r0.xyz, aN.xyz), dot(pc.r1.xyz, aN.xyz), dot(pc.r2.xyz, aN.xyz)); vUv = aUv; vC = aC; vM = aM; vL = aP * s; vLn = aN.xyz; vAo = float(aM.w) / 255.0; vK = pc.k; gl_Position = u.vp * vec4(w - u.cam.xyz, 1);
}
