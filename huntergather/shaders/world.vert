#version 450
#include "common.glsl"
#include "xform.glsl"
layout(location = 0) out vec3 vP; layout(location = 1) out vec3 vN; layout(location = 2) out vec2 vUv; layout(location = 3) out vec4 vC; layout(location = 4) flat out uvec4 vM; layout(location = 5) out vec3 vL; layout(location = 6) out vec3 vLn; layout(location = 7) out float vAo; layout(location = 8) flat out vec4 vK; layout(location = 9) out vec3 vQ; layout(location = 10) flat out float vFace;
void main() {
    vFace = aN.w;
    vec3 l = local(), w = place(l, u.cam.w), a = vec3(pc.r0.x, pc.r1.x, pc.r2.x), b = vec3(pc.r0.y, pc.r1.y, pc.r2.y), c = vec3(pc.r0.z, pc.r1.z, pc.r2.z); float s = length(a); vec3 n = aN.xyz * (dot(a, a) / max(vec3(dot(a, a), dot(b, b), dot(c, c)), 1e-9));   // stretched finds: the normal goes the other way
    vP = w; vN = vec3(dot(pc.r0.xyz, n), dot(pc.r1.xyz, n), dot(pc.r2.xyz, n)); vUv = aUv; vC = aC; vM = aM; vL = aP * s; vLn = aN.xyz; vAo = float(aM.w) / 255.0; vK = pc.k; vQ = aP; gl_Position = u.vp * vec4(w - u.cam.xyz, 1);
}
