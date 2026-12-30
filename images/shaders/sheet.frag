#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(location = 1) in vec3 vW;
layout(location = 0) out vec4 o;

bool blocked(vec3 a, vec3 b, int self) {
    for (int j = 0; j < g.cnt.x; j++) {
        if (j == self) continue; vec3 n = cross(g.shU[j].xyz, g.shV[j].xyz), c = g.shC[j].xyz; float f0 = dot(n, a - c), f1 = dot(n, b - c); if (f0 * f1 >= 0.0) continue;
        vec3 q = mix(a, b, f0 / (f0 - f1)) - c; if (abs(dot(q, g.shU[j].xyz)) <= g.shU[j].w && abs(dot(q, g.shV[j].xyz)) <= g.shV[j].w) return true;
    }
    return false;
}
void main() {
    if (pc.i.x < 0) {
        // attention creeps in from the frame
        vec2 a = min(uv - g.frame.xy, g.frame.zw - uv); float px = g.misc.w / 720.0, d = min(a.x, a.y) / px; if (d < 0.0) discard;
        float k = g.misc.y, amount = clamp(k * 1.05 - d / (20.0 + 190.0 * k * k), 0.0, 1.0); if (amount <= 0.02) discard;
        float b = blots(uv / px / 8.0, amount, 3.0 + floor(g.misc.x * 9.0)); float ink = blotInk(b, uv / px / 8.0); if (ink <= 0.0) discard; o = vec4(g.fg.rgb, ink); return;
    }
    int s = pc.i.x; vec3 n = cross(g.shU[s].xyz, g.shV[s].xyz); float camSide = sign(dot(n, g.cam.xyz - vW)), ink = 0.0;
    float nearI = 0.0, farI = 0.0, rim = 0.0;
    for (int e = 0; e < g.cnt.y; e++) {
        vec3 v = vW - g.eyeP[e].xyz; float l = length(v), c = dot(v / l, g.eyeD[e].xyz), ang = acos(clamp(c, -1.0, 1.0)), half1 = acos(g.eyeP[e].w); bool front = sign(dot(n, g.eyeP[e].xyz - vW)) == camSide;
        float edge = ang - half1; float w = max(fwidth(edge), 1e-5); if (edge > 0.05 || blocked(g.eyeP[e].xyz, vW, s)) continue;
        // its outline, dashed on the far side
        float px = g.misc.w / 720.0, line = clamp(px * 0.9 + 0.5 - abs(edge) / w, 0.0, 1.0); if (!front && fract((uv.x + uv.y) * 5.0) > 0.45) line = 0.0; rim = max(rim, line);
        if (edge < 0.0) { float a = g.eyeD[e].w * (0.40 + 0.48 * smoothstep(0.0, 1.0, -edge / half1)); if (front) nearI = max(nearI, a); else farI = max(farI, a); }
    }
    // solid blots: the light is on the side you are looking at. Small rings: it is on the other side
    if (nearI > 0.0) ink = max(ink, blotInk(blots(uv / 0.115, nearI, float(s) + 1.0), uv / 0.115));
    if (farI > 0.0) { float b = blots(uv / 0.17, farI * 0.75, float(s) + 11.0); ink = max(ink, blotInk(abs(b + 0.06) - 0.045, uv / 0.17)); }
    // a little dirt from the copier along one edge
    float dirt = 1.0 - (g.shV[s].w - uv.y) / 0.5; if (dirt > 0.0) ink = max(ink, blotInk(blots(uv / 0.075, dirt * 0.42 * smoothstep(0.35, 0.65, vnoise(vec3(uv * 1.1, float(s) * 7.0))), float(s) + 21.0) + 0.02, uv / 0.075));
    ink = max(ink, rim); if (ink <= 0.0) discard; o = vec4(g.fg.rgb, ink);
}
