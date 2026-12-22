#version 460
layout(location = 0) in vec2 u; layout(location = 1) in vec4 col; layout(location = 2) flat in vec3 q; layout(location = 0) out vec4 o;
layout(set = 0, binding = 2) uniform sampler2D font;
// q.x: kind + corner radius / 64    kinds: 0 plain, 1 text (q.y: half stroke, q.z: distance to pixels), 2 rounded box, 3 its outline, 4 soft shadow (u: pixels from the middle, q.yz: half size), 5 line (u.y: pixels from the middle, q.y: half width)
float box(vec2 p, vec2 h, float r) { vec2 d = abs(p) - h + r; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - r; }
void main() {
    int k = int(floor(q.x + 0.001)); float r = max(0.0, fract(q.x + 0.001) - 0.001) * 64.0, a = 1.0;
    if (k == 1) { float d = (1.0 - texture(font, u).r) * 2.4; a = clamp((q.y - d) * q.z + 0.5, 0.0, 1.0); }
    else if (k == 2) a = clamp(0.5 - box(u, q.yz, r), 0.0, 1.0);
    else if (k == 3) a = clamp(1.1 - abs(box(u, q.yz - 0.6, r)), 0.0, 1.0);
    else if (k == 4) { float d = box(u, q.yz - r, r * 0.5); a = pow(clamp(1.0 - d / r, 0.0, 1.0), 2.0); if (d < 0.0) a = 1.0; }
    else if (k == 5) a = clamp(q.y - abs(u.y) + 0.5, 0.0, 1.0);
    o = vec4(col.rgb, col.a * a);
}
