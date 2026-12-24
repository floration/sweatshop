#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// view.frag - what the camera sees, a few samples per pixel, blended into everything gathered so far
layout(location = 0) out vec4 o;

vec3 look(vec3 ro, vec3 rd, int ch) {
    vec3 col = vec3(0), thr = vec3(1);
    for (int k = 0; k < 2; k++) {
        int id; float t, tt = rd.y < -1e-4 ? -ro.y / rd.y : 1e9; vec3 lp, g; bool hit = hitDice(ro, rd, -1, id, t, lp, g);
        if (hit && t < tt) return col + thr * shadeDie(id, ro + rd * t, lp, g, rd, ch);
        if (tt > 1e8) return col + thr * (k == 0 ? sky[3].rgb : skyBase(rd) * 0.12 + env(rd) * 0.05);
        vec3 p = ro + rd * tt; col += thr * tableCol(p.xz); float gl = tab[0].y, far = smoothstep(9.0, 26.0, length(p.xz)); if (gl < 0.01 || k == 1 || far > 0.99) return col;
        float F = schlick(-rd.y, 0.045) * smoothstep(0.0, 0.25, gl) * (1.0 - far); thr *= F; rd = reflect(rd, vec3(0, 1, 0)); rd = normalize(rd + rndBall() * (1.0 - gl) * 0.35); if (rd.y < 0.001) rd.y = 0.001; ro = vec3(p.x, 1e-3, p.z);
    }
    return col;
}
void main() {
    seedRnd(uvec2(gl_FragCoord.xy), uint(pc.fr.x)); vec3 c = vec3(0);
    for (int s = 0; s < pc.fr.y; s++) {
        vec2 j = vec2(rnd() + rnd(), rnd() + rnd()) - 1.0, q = ((gl_FragCoord.xy + j * 0.75) / pc.res.xy * 2.0 - 1.0) * vec2(1, -1); float tf = cam[2].w;
        vec3 rd = cam[3].xyz + cam[1].xyz * q.x * tf * cam[1].w + cam[2].xyz * q.y * tf, ro = cam[0].xyz; float lens = tab[3].x;
        if (lens > 0.0) { float a = rnd() * 2.0 * PI, r = sqrt(rnd()) * lens; vec3 off = (cam[1].xyz * cos(a) + cam[2].xyz * sin(a)) * r; vec3 f = ro + rd * cam[3].w; ro += off; rd = f - ro; }
        vec3 v = look(ro, normalize(rd), (s + pc.fr.w) % 3); if (any(isnan(v)) || any(isinf(v))) v = vec3(0); c += min(v, vec3(45.0));
    }
    o = vec4(c / float(pc.fr.y), pc.res.z);
}
