#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 1) in vec4 col; layout(location = 2) flat in vec4 q; layout(location = 3) flat in uint ty; layout(location = 0) out vec4 o;
float rr(vec2 p, vec2 h, float r) { vec2 d = abs(p) - h + r; return length(max(d, 0.)) + min(max(d.x, d.y), 0.) - r; }
float star(vec2 p, float r) { const vec2 a = vec2(.809016994375, -.587785252292), b = vec2(-a.x, a.y); p.x = abs(p.x); p -= 2. * max(dot(a, p), 0.) * a; p -= 2. * max(dot(b, p), 0.) * b; p.x = abs(p.x); p.y -= r; vec2 ba = .45 * vec2(-a.y, a.x) - vec2(0, 1); float h = clamp(dot(p, ba) / dot(ba, ba), 0., r); return length(p - ba * h) * sign(p.y * ba.x - p.x * ba.y); }
void main() {
    float a = 1.; vec3 c = col.rgb;
    if (ty == 0u || ty == 4u) { float d = rr(uv, q.xy, q.z), w = max(q.w, fwidth(uv.x)); a = clamp(.5 - d / w, 0., 1.); if (ty == 4u) { a *= clamp(.5 + (d + 1.4) / w, 0., 1.); } if (q.w > 100.) a = a * a * (3. - 2. * a); else if (q.w > 2.) a = a * a; }
    else if (ty == 1u) { float s = (texture(fontTex, uv).r - .5) * q.x + q.y; a = clamp(s + .5, 0., 1.); }
    else if (ty == 6u) {   // a panel: two corners cut off, a thin light line round it
        vec2 h = q.xy; float d = max(abs(uv.x) - h.x, abs(uv.y) - h.y); d = max(d, (q.z - (uv.x + h.x) - (uv.y + h.y)) * .7071); d = max(d, (q.z - (h.x - uv.x) - (h.y - uv.y)) * .7071); float w = fwidth(uv.x); a = clamp(.5 - d / w, 0., 1.); c = mix(c, vec3(.95, .90, .75), .22 * clamp(.5 + (d + q.w) / w, 0., 1.)); }
    else if (ty == 2u || ty == 3u) { vec4 t = ty == 2u ? texture(thumbTex, uv) : texture(liveTex, uv); a = clamp(t.a, 0., 1.); c = tone(t.rgb / max(t.a, .02)); if (q.x > .5) { c = col.rgb; } else c *= col.rgb; }
    else if (ty == 5u) { float d = star(vec2(uv.x, -uv.y), q.x), w = fwidth(uv.x); a = clamp(.5 - d / w, 0., 1.); if (uv.x > q.y) c = vec3(.80, .74, .64); }
    o = vec4(c, a * col.a);
}
