#version 450
// a plant or a rock, drawn many times: where, how large (below 0: a dark one), how turned
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 ink; vec4 res; } U;
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inUv;
layout(location = 2) in vec4 inCol;
layout(location = 3) in vec4 inNrm;
layout(location = 4) in vec4 iPos;
layout(location = 5) in vec4 iRot;
layout(location = 0) out vec3 vCol;
layout(location = 1) out vec2 vUv;
layout(location = 2) out vec4 vNrm;
layout(location = 3) out vec3 vWorld;
layout(location = 4) flat out int vMat;
vec3 rot(vec3 v) { vec3 t = 2.0 * cross(iRot.xyz, v); return v + iRot.w * t + cross(iRot.xyz, t); }
void main() {
    vec3 p = rot(inPos * abs(iPos.w));
    if (inUv.x < 0.5) { float k = max(inPos.y, 0.0) * 0.012 * abs(iPos.w); p.xz += vec2(sin(U.cam.w * 1.3 + iPos.x * 0.12 + inPos.x), cos(U.cam.w * 1.1 + iPos.z * 0.12 + inPos.z)) * k; }      // wind
    p += iPos.xyz; vCol = inCol.rgb * (iPos.w < 0.0 ? 0.55 : 1.0); vUv = vec2(0); vNrm = vec4(rot(inNrm.xyz), 0); vWorld = p; vMat = int(inCol.a * 255.0 + 0.5); gl_Position = U.vp * vec4(p, 1.0);
}
