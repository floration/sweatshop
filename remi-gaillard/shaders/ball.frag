#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "light.glsl"
layout(push_constant) uniform PC { vec4 pos; vec4 q; vec4 sq; vec4 col; } pc;
layout(set = 0, binding = 6) uniform samplerCube ballC;
layout(set = 0, binding = 7) uniform samplerCube ballN;
layout(set = 0, binding = 8) uniform samplerCube ballH;
layout(location = 0) in vec3 vDir;
layout(location = 1) in vec3 vPos;
layout(location = 0) out vec4 o;
vec3 rot(vec4 q, vec3 v) { return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + q.w * v); }
void main() {
    vec4 c = texture(ballC, vDir), t = texture(ballN, vDir); int me = int(pc.col.w) & 15, view = int(pc.col.w) >> 4; vec3 nm = t.xyz * 2.0 - 1.0; float l = length(nm), rough = t.w;
    if (view > 0) { vec3 d = normalize(vDir); o = vec4(view == 1 ? pow(c.rgb, vec3(1.0 / 2.2)) : view == 2 ? t.xyz : view == 3 ? vec3(rough) : view == 4 ? vec3(c.a) : vec3(texture(ballH, d).r), 1.0); return; }      // one map by itself, for the self-test's picture
    rough = clamp(rough + (1.0 - l) * 1.2, 0.05, 1.0);      // where the creases are too fine to see they make it duller instead
    vec3 n = normalize(rot(pc.q, nm / max(l, 1e-3))), up = normalize(vPos - pc.pos.xyz); Surf s; s.alb = c.rgb * mix(vec3(1.0), pc.col.rgb, smoothstep(0.05, 0.3, c.g)); s.n = n; s.rough = rough; s.spec = 1.0; s.wrap = 0.10;
    float ground = clamp((vPos.y - 0.0) / (pc.pos.w * 1.2), 0.0, 1.0); s.ao = c.a * mix(mix(0.35, 1.0, ground), 1.0, smoothstep(-0.9, 0.6, up.y)) * bodyAO(vPos, n, me);
    float vis = mapVis(vPos, up, true) * bodyVis(vPos, me); vec3 r = light(s, vPos, vis); o = vec4(screen(finish(r, vPos)), 1.0);
}
