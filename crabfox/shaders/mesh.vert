#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// N64-style (after carpet): lighting, fog and the matcap's texture coordinates are all worked out per vertex
// (Gouraud shading, per-vertex fog, texgen like G_TEXTURE_GEN) and only interpolated across each triangle.
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 light; layout(location=2) out vec3 wp; layout(location=3) out vec4 c; layout(location=4) flat out int mat;
// c is smooth (not flat): the world map blends its ground colours across each triangle; one-colour pieces look the same
layout(location=5) flat out float diss;   // the spare normal byte: how far this piece has dissolved (0 solid)
layout(location=6) out vec3 add;          // light added on top (rim, caustics)
layout(location=7) out vec4 fog;          // rgb fog colour toward this vertex, a how much
layout(location=8) out vec2 mc;           // matcap coordinates
void main() {
    rel = pos - v.cam.xyz; wp = pos; c = col; mat = int(col.a*255.0 + 0.5); diss = mat == 7 ? 0.0 : nrm.w;
    gl_Position = v.vp * vec4(rel, 1.0);
    float d = length(rel); vec3 dir = rel / max(d, 1e-4); float u = uwAmt();
    vec3 n = nrm.xyz; n = dot(n, n) > 1e-4 ? normalize(n) : vec3(0.0, 1.0, 0.0);
    float cau = (mat == 2 || mat == 5 || u <= 0.001) ? 0.0 : caustic(vec2(wp.x, wp.z - v.misc.x), v.cam.w) * max(n.y, 0.0) * u * (1.0 - 0.6 * darkAmt());
    light = vec3(1.0); add = vec3(0.0); mc = vec2(0.5);
    if (mat == 1) light = vec3(1.6);
    else if (mat == 3 || mat == 4 || mat == 6) {   // matcap texgen, in a frame facing the eye so off-centre things don't smear
        vec3 e = -dir; vec3 ax = normalize(vec3(e.z, 0.0, -e.x)); vec3 ay = cross(e, ax);
        mc = vec2(dot(ax, n), -dot(ay, n)) * 0.49 + 0.5;
        light = lights(rel, n) * 0.5;   // on top of the matcap
        add = vec3(0.4, 0.8, 0.9) * cau * 0.35;
    } else if (mat == 0 || mat == 7) {
        if (mat == 7) mc.x = nrm.w;   // the canyon: how much of it is rock here (the rest is sand)
        vec3 key = normalize(vec3(-0.35, 0.85, 0.6));
        float k = max(dot(n, key), 0.0);
        float rim = pow(1.0 - max(dot(n, -dir), 0.0), 3.0);
        float back = max(dot(n, sunDir()), 0.0);
        vec3 warm = mix(vec3(1.0, 0.55, 0.40), vec3(0.30, 0.65, 0.85), u);   // sunset glow above, blue scatter below
        vec3 low = vec3(1.0, 0.55, 0.35);
        if (v.ext.w > 1.5 && v.ext.w < 2.5) { warm = vec3(0.60, 0.75, 0.85); low = vec3(0.95, 0.92, 0.80); }   // Palm Beach by day: white light, no sunset on the edges
        if (v.ext.w > 2.5 && v.ext.w < 3.5) { warm = vec3(0.85, 0.80, 0.35); low = vec3(0.95, 0.85, 0.40); }   // Mango Falls: gold
        if (v.ext.w > 5.5) { warm = mix(v.fogCol.rgb, vec3(1.0), 0.20); low = v.fogCol.rgb; }   // the other islands: the edges take the sky's own colour
        warm = mix(warm, vec3(0.25, 0.42, 0.95), v.ext.y);   // night and caves: a cold blue edge instead
        light = vec3(v.sun.w + k*0.9*(1.0 - v.sun.y)) * mix(vec3(1.0), vec3(0.72, 0.86, 1.15), v.ext.y) + mix(low, vec3(0.35, 0.5, 0.95), v.ext.y) * back * 0.45 * (1.0 - u) + lights(rel, n) + vec3(0.5, 0.9, 1.0) * cau * 0.7;
        add = warm * rim * 0.30;
    }
    fog = vec4(haze(dir), fogAmt(d));
}
