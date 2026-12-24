#version 460
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 N; layout(location = 0) out vec4 o;
void main() { // pc.a.x: 0 what is in plain sight, 1 all of it, through trees and hills   pc.a.y: how far it has faded in
    vec3 v = S.cam.xyz - wp; float d = length(v), nv = dot(normalize(N), v / d); if (nv < 0) discard; float rim = (1 - nv) * (1 - nv);
    float a = pc.a.x > 0.5 ? (0.34 + 0.36 * rim) * smoothstep(2.0, 6.0, d) : 0.16 + 0.55 * rim; /* close by it must not shine through your own hands */
    a *= pc.a.y * (0.88 + 0.12 * sin(S.cam.w * 3.0)); o = vec4(vec3(1.0, 0.36, 0.05) * (1.5 + min(d, 200.0) * 0.02) * a, a);
}
