#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "light.glsl"
#include "boot.glsl"
#include "bend.glsl"
layout(push_constant) uniform PC { vec4 X, Y, Z, k; } pc;
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec3 vUv;
layout(location = 2) in vec3 vNrm;
layout(location = 3) flat in int vPart;
layout(location = 4) in vec3 vWorld;
layout(location = 5) in vec3 vOwn;
layout(location = 0) out vec4 o;

void main() {
    vec3 p = vOwn, n = normalize(vNrm), P = vWorld; float px = max(length(fwidth(p)) * 0.6, 1e-5);      // the size of a pixel on the boot, in meters
    Surf s; s.alb = lin(vCol); s.rough = 0.4; s.spec = 1.0; s.ao = 1.0; s.wrap = 0.0;
    bFold = clamp(pc.k.x / 0.7, 0.0, 1.0);
    // the relief: how the height changes along the surface tilts the normal
    if (vPart == 0 || vPart == 5) {
        vec3 a = normalize(cross(n, abs(n.x) < 0.8 ? vec3(1, 0, 0) : vec3(0, 0, 1))), b = cross(n, a); float e = clamp(px, 0.00018, 0.002), h = relief(p, vPart, px);
        n = normalize(n - (a * (relief(p + a * e, vPart, px) - h) + b * (relief(p + b * e, vPart, px) - h)) / e);
    }
    paint(s, p, vUv, n, vPart, px);
    n = bendNrm(n, p, pc.k.x); s.n = normalize(pc.X.xyz * n.x + pc.Y.xyz * n.y + pc.Z.xyz * n.z);
    o = vec4(screen(finish(light(s, P, mapVis(P, s.n, true) * bodyVis(P, -1, true)), P)), 1.0);
}
