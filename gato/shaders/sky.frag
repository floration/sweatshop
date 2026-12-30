#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
// a painted board with sawn out clouds in front of it
float puffs(vec2 q, vec2 shift) {
    float m = 9.; q -= shift; float t = V.misc.x * .0016; const vec3 C[11] = vec3[](vec3(.3, .24, .046), vec3(.95, .36, .040), vec3(1.55, .22, .052), vec3(2.2, .40, .038), vec3(2.85, .25, .048), vec3(3.5, .21, .040), vec3(4.1, .36, .050), vec3(4.7, .23, .038), vec3(5.25, .31, .045), vec3(5.8, .20, .046), vec3(6.2, .46, .036));
    const vec3 S[8] = vec3[](vec3(-1.5, -.25, .55), vec3(-.75, .15, .8), vec3(.15, .35, 1.), vec3(1., .05, .78), vec3(1.7, -.28, .5), vec3(0, -.3, .7), vec3(.8, -.35, .6), vec3(-.8, -.35, .6));
    for (int i = 0; i < 11; i++) { float dx = mod(q.x - C[i].x - t * (1. + .3 * float(i % 3)) + 3.14159, 6.28318) - 3.14159; vec2 d = vec2(dx * cos(C[i].y), q.y - C[i].y); if (abs(d.x) > C[i].z * 3.) continue; float k = 9.; for (int j = 0; j < 8; j++) k = min(k, length(d - S[j].xy * C[i].z) - S[j].z * C[i].z); k = max(k, -(d.y + .6 * C[i].z)); m = min(m, k); } return m;
}
void main() {
    vec2 n = uv * 2. - 1.; vec3 d = normalize(V.cf.xyz + V.cr.xyz * n.x * V.cr.w - V.cu.xyz * n.y * V.cu.w); vec2 q = vec2(atan(d.x, d.z) + 3.14159, asin(clamp(d.y, -1., 1.)));
    vec3 c = mix(vec3(.347, .631, .737), vec3(.078, .333, .597), smoothstep(.02, .62, q.y)); float g = vn(vec3(q.x * 5., q.y * 160., 1.)) * .6 + vn(vec3(q.x * 12., q.y * 330., 5.)) * .4; vec2 a = vec2(d.x, d.z) * 3.; g = mix(g, .5, smoothstep(.9, 1.3, q.y)); c *= .92 + .16 * g;
    float s = puffs(q, vec2(.010, -.012)); c *= 1. - .30 * smoothstep(.014, -.010, s); float m = puffs(q, vec2(0)), w = fwidth(q.y) * 1.2; vec3 cl = vec3(1.22, 1.10, .90) * (.95 + .08 * vn(vec3(q.x * 9., q.y * 120., 9.))); c = mix(c, cl, clamp(.5 - m / w, 0., 1.));
    o = vec4(c, 1);
}
