#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "lighting.glsl"
layout(push_constant) uniform PC { vec4 off; vec4 texo; } pc;   // off: chunk origin relative to the eye, texo: chunk origin for texturing (w: 1 = per-vertex lighting)
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 wp; layout(location=3) out vec3 c; layout(location=4) flat out int mat; layout(location=5) out vec4 sp;
// per-vertex (Gouraud) lighting, the N64 way: the fill light, the unshadowed sun, the sun's highlight and the
// fresnel/reflection vector are worked out here at the corners and interpolated across the triangle
layout(location=6) out vec3 vFill; layout(location=7) out vec3 vSun; layout(location=8) out vec2 vSpec; layout(location=9) out vec3 vRefl; layout(location=10) out float kind;
void main() {
    int m = int(col.a * 255.0 + 0.5);
    rel = pos + pc.off.xyz; wp = pos + pc.texo.xyz; n = nrm.xyz; mat = m; kind = nrm.w;
    c = pow(col.rgb, vec3(2.2)); vec3 nn = nrm.xyz;
    if (m == 25) {   // a power line: a bare centre line in the mesh, widened here to a pixel or so, and thinned away to nothing far off
        float d = length(rel), w = max(0.014, d * v.camU.w * 1.1 / v.misc.w) * (1.0 - smoothstep(150.0, 260.0, d));
        rel += normalize(cross(normalize(nrm.xyz), rel)) * (col.r > 0.5 ? w : -w); wp = rel - pc.off.xyz + pc.texo.xyz; nn = vec3(0.0, 1.0, 0.0); n = nn; mat = m = 13; c = vec3(0.012);
    } else if (m == 26) { rel.y -= smoothstep(60.0, 115.0, length(rel)) * 1.6; }   // grass and flowers sink into the ground before they get small enough to sparkle
    sp = v.shadow * vec4(rel + nrm.xyz * 0.06, 1.0);
    gl_Position = v.vp * vec4(rel, 1.0);
    if (pc.texo.w > 0.5) {
        vec3 N = normalize(nn); vec3 Vd = normalize(-rel);
        if (m == 15 && dot(N, Vd) < 0.0) N = -N;   // leaves are two-sided
        vFill = fillLight(rel, N);
        vSun = v.sunCol.rgb * max(dot(N, v.sun.xyz), 0.0);
        float shin = shinOf(m); vec3 hv = normalize(v.sun.xyz + Vd);
        vSpec = vec2(pow(max(dot(N, hv), 0.0), shin) * (shin + 8.0) / 80.0, pow(1.0 - clamp(dot(Vd, N), 0.0, 1.0), 5.0));
        vRefl = reflect(-Vd, N);
    } else { vFill = vec3(0); vSun = vec3(0); vSpec = vec2(0); vRefl = vec3(0, 1, 0); }
}
