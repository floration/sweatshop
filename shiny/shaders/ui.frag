#version 460
layout(location = 0) flat in vec4 vA; layout(location = 1) flat in vec4 vB; layout(location = 2) in vec4 vC; layout(location = 0) out vec4 o;
// vB = (radius, thickness, kind, -). 0 flat triangle, 1 capsule from A.xy to A.zw, 2 rounded box at A.xy half size A.zw, 3 its outline, 4 soft glow
void main() {
    vec2 p = gl_FragCoord.xy; float a = 1.; int k = int(vB.z + .5);
    if (k == 1) { vec2 d = vA.zw - vA.xy, q = p - vA.xy; float h = clamp(dot(q, d) / max(dot(d, d), 1e-5), 0., 1.); a = clamp(vB.x + .5 - length(q - d * h), 0., 1.); }
    else if (k == 2 || k == 3) { vec2 q = abs(p - vA.xy) - vA.zw + vB.x; float d = length(max(q, 0.)) + min(max(q.x, q.y), 0.) - vB.x; a = k == 2 ? clamp(.5 - d, 0., 1.) : clamp(.5 - (abs(d + vB.y * .5) - vB.y * .5), 0., 1.); }
    else if (k == 4) { float d = length((p - vA.xy) / vA.zw); a = clamp(1. - d, 0., 1.); a *= a; }
    a *= vC.a; o = vec4(vC.rgb * a, a);
}
