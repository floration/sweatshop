#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 1) in vec4 col; layout(location = 2) flat in vec4 q; layout(location = 3) flat in uint ty; layout(location = 0) out vec4 o;
float rr(vec2 p, vec2 h, float r) { vec2 d = abs(p) - h + r; return length(max(d, 0.)) + min(max(d.x, d.y), 0.) - r; }
void main() {
    float a = 1.; vec3 c = col.rgb;
    if (ty == 0u || ty == 4u) { float d = rr(uv, q.xy, q.z), w = max(q.w, fwidth(uv.x)); a = clamp(.5 - d / w, 0., 1.); if (ty == 4u) a *= clamp(.5 + (d + 1.6) / w, 0., 1.); if (q.w > 2.) a = a * a; }   // a box with round corners, solid or its outline
    else if (ty == 1u) { float s = (texture(fontTex, uv).r - .5) * q.x + q.y; a = clamp(s + .5, 0., 1.); }   // letters
    else if (ty == 2u) { float s = texture(fontTex, uv).r * 2.; a = clamp(s, 0., 1.); a = a * a * a; }   // the light round a neon letter
    else if (ty == 3u) { vec2 p = uv; float r = q.x, d; int k = int(q.y + .5); p = vec2(p.x, -p.y);   // the sign of a job: crate, drop, plug, star
        if (k == 0) d = max(rr(p, vec2(r * .86), r * .16), -max(rr(p, vec2(r * .60), r * .05), -(abs(abs(p.x) - abs(p.y)) * .707 - r * .11)));
        else if (k == 1) { vec2 e = p + vec2(0., r * .25); float t = clamp((p.y + r * .25) / (r * 1.2), 0., 1.); d = length(vec2(p.x, min(e.y, 0.))) - r * .70; d = p.y > -r * .25 ? abs(p.x) - r * .70 * (1. - t * t * (1.4 - .4 * t)) : d; d *= .8; d = max(d, r * -1.); d = max(d, -(length(p + vec2(0., r * .28)) - r * .26)); }
        else if (k == 2) { d = rr(p + vec2(0., r * .02), vec2(r * .58, r * .36), r * .16); d = min(d, rr(vec2(abs(p.x) - r * .28, p.y - r * .58), vec2(r * .10, r * .34), r * .08)); d = min(d, rr(p + vec2(0., r * .66), vec2(r * .11, r * .36), r * .08)); }
        else { float g = atan(p.x, p.y); d = length(p) - r * (.62 + .30 * cos(g * 5.)); d *= .7; }
        float w = fwidth(uv.x); a = clamp(.5 - d / w, 0., 1.); }
    else if (ty == 6u) { vec2 h = q.xy; float d = rr(uv, h, q.z), w = fwidth(uv.x); a = clamp(.5 - d / w, 0., 1.); c = mix(c * (1.12 - .24 * (uv.y + h.y) / (2. * h.y)), vec3(.62, .70, .72), .20 * clamp(.5 + (d + q.w) / w, 0., 1.)); }   // a panel, with a thin light line round it
    o = vec4(c, a * col.a);
}
