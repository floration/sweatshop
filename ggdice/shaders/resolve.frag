#version 450
#extension GL_GOOGLE_include_directive : require
#define LITE
#include "common.glsl"
// resolve.frag - the swift picture while something moves: this frame is laid over what was on screen before, carried along
// with the camera. Where the old picture cannot be right (it is outside what its neighbors here look like) it is pulled back.
layout(binding = 4) uniform sampler2D hdr;    // what was shown last
layout(binding = 6) uniform sampler2D curT;   // this frame, in the upper left pc.fr.xy pixels
layout(location = 0) out vec4 o;
// res: w h, how much this frame counts, 1 if there is an old picture. fr: size of this frame
vec3 sq(vec3 c) { return c / (1.0 + max(c.r, max(c.g, c.b))); }   // bright sparks must not outweigh everything else
vec3 un(vec3 c) { return c / max(1.0 - max(c.r, max(c.g, c.b)), 1e-3); }
vec3 tap(vec2 uv) { return sq(max(textureLod(hdr, uv, 0.0).rgb, 0.0)); }
vec3 hist(vec2 uv) {   // the old picture read sharply (Catmull-Rom): plain blending between four pixels, frame after frame, puts everything that moves out of focus
    vec2 sz = pc.res.xy, p = uv * sz, c = floor(p - 0.5) + 0.5, f = p - c;
    vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f)), w1 = 1.0 + f * f * (-2.5 + 1.5 * f), w2 = f * (0.5 + f * (2.0 - 1.5 * f)), w3 = f * f * (-0.5 + 0.5 * f), w12 = w1 + w2;
    vec2 t0 = (c - 1.0) / sz, t3 = (c + 2.0) / sz, t12 = (c + w2 / w12) / sz;
    vec3 r = tap(vec2(t0.x, t0.y)) * w0.x * w0.y + tap(vec2(t12.x, t0.y)) * w12.x * w0.y + tap(vec2(t3.x, t0.y)) * w3.x * w0.y
           + tap(vec2(t0.x, t12.y)) * w0.x * w12.y + tap(vec2(t12.x, t12.y)) * w12.x * w12.y + tap(vec2(t3.x, t12.y)) * w3.x * w12.y
           + tap(vec2(t0.x, t3.y)) * w0.x * w3.y + tap(vec2(t12.x, t3.y)) * w12.x * w3.y + tap(vec2(t3.x, t3.y)) * w3.x * w3.y;
    return max(r, 0.0);
}
void main() {
    ivec2 lim = ivec2(pc.fr.xy) - 1, at = ivec2(gl_FragCoord.xy * vec2(pc.fr.xy) / pc.res.xy); vec3 c = vec3(0), m1 = vec3(0), m2 = vec3(0);
    for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { vec3 s = sq(max(texelFetch(curT, clamp(at + ivec2(x, y), ivec2(0), lim), 0).rgb, 0.0)); if (x == 0 && y == 0) c = s; m1 += s; m2 += s * s; }
    m1 /= 9.0; vec3 sd = sqrt(max(m2 / 9.0 - m1 * m1, 0.0)), res = mix(c, m1, 0.6);
    if (pc.res.w > 0.5) {   // where was this spot in the last picture? What the eye sees first decides: a die, a prop or the table
        vec2 uv = gl_FragCoord.xy / pc.res.xy, q = (uv * 2.0 - 1.0) * vec2(1, -1); float tf = cam[2].w; vec3 ro = cam[0].xyz, rd = normalize(cam[3].xyz + cam[1].xyz * q.x * tf * cam[1].w + cam[2].xyz * q.y * tf);
        int id; float t, tt = rd.y < -1e-4 ? -ro.y / rd.y : 1e4; vec3 lp, g; bool hit = hitDice(ro, rd, -1, id, t, lp, g) && t < tt; float far = hit ? t : tt; PHit h; if (cnt.w > 0 && hitProps(ro, rd, far, false, h)) far = h.t; far = min(far, 1e4);
        vec3 wp = ro + rd * far; if (hit && far == t) wp = pdie[id * 4 + 3].xyz + pdie[id * 4].xyz * lp.x + pdie[id * 4 + 1].xyz * lp.y + pdie[id * 4 + 2].xyz * lp.z;   // a die takes its picture along as it rolls
        vec3 v = wp - pcam[0].xyz; float z = dot(v, pcam[3].xyz), ptf = pcam[2].w; vec2 pu = vec2(dot(v, pcam[1].xyz) / (z * ptf * pcam[1].w), -dot(v, pcam[2].xyz) / (z * ptf)) * 0.5 + 0.5;
        if (z > 1e-3 && pu.x > 0.0 && pu.y > 0.0 && pu.x < 1.0 && pu.y < 1.0) { vec3 old = hist(pu); old = clamp(old, m1 - sd * 1.5, m1 + sd * 1.5); res = mix(old, mix(c, m1, 0.08), pc.res.z); }
    }
    o = vec4(un(res), 1.0);
}
