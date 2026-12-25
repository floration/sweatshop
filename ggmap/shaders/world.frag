#version 450
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 p; } pc;
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 vNrm;
layout(location = 2) in vec2 vUv;
layout(location = 3) in vec4 vTint;
layout(location = 0) out vec4 o;
float lines(vec2 p, float g) { vec2 q = p / g, w = max(fwidth(q), vec2(1e-6)); vec2 d = abs(fract(q - 0.5) - 0.5) / w; return (1.0 - min(min(d.x, d.y), 1.0)) * (1.0 - smoothstep(0.12, 0.45, max(w.x, w.y))); }
float axisLine(float v) { return 1.0 - min(abs(v) / max(fwidth(v), 1e-6) / 1.4, 1.0); }
void main() {
    vec3 n = normalize(vNrm), a = abs(n); vec2 g = a.z >= a.x && a.z >= a.y ? vPos.xy : a.x >= a.y ? vPos.yz : vPos.xz; float gs = pc.cam.w;
    if (pc.p.x > 1.5) {   // the grid around a shape being drawn: vUv is measured from its middle, p.yz is its half size, p.w how far the grid fades out past it
        float fade = 1.0 - smoothstep(0.0, 1.0, length(max(abs(vUv) - pc.p.yz, vec2(0.0))) / pc.p.w); float s = lines(g, gs) * 0.6, b = lines(g, gs * 8.0) * 0.95;
        o = vec4(vTint.rgb, max(s, b) * fade); if (o.a < 0.004) discard; return;
    }
    if (pc.p.x > 0.5) {   // the construction grid
        float far = pc.p.y; vec2 rel = g - (a.z >= a.x && a.z >= a.y ? pc.cam.xy : a.x >= a.y ? pc.cam.yz : pc.cam.xz); float fade = pc.p.z > 0.5 ? 1.0 : 1.0 - smoothstep(far * 0.35, far, length(rel));
        float s = lines(g, gs) * 0.26, b = lines(g, gs * 8.0) * 0.55, c = lines(g, 1024.0) * 0.8; float v = max(max(s, b), c); vec3 col = vec3(0.62, 0.66, 0.62); float ax = axisLine(g.y), ay = axisLine(g.x); if (ax > 0.01) { col = mix(col, vec3(0.80, 0.30, 0.24), ax); v = max(v, ax * 0.9); } if (ay > 0.01) { col = mix(col, vec3(0.35, 0.70, 0.32), ay); v = max(v, ay * 0.9); }
        o = vec4(col, v * fade * pc.p.w); if (o.a < 0.004) discard; return;
    }
    vec4 t = texture(tex, vUv); if (t.a < 0.5) discard; vec3 c = t.rgb;
    if (pc.p.z > 0.5) { vec3 v = normalize(pc.cam.xyz - vPos); float l = 0.60 + 0.30 * dot(n, normalize(vec3(0.35, 0.55, 0.85))) + 0.16 * max(dot(n, v), 0.0); c *= l; }
    c = mix(c, c * 0.35 + vTint.rgb * 0.65, vTint.a);
    if (pc.p.y > 0.5) { float s = lines(g, gs) * 0.45, b = lines(g, gs * 8.0) * 0.8; float k = dot(c, vec3(0.3, 0.6, 0.1)); c = mix(c, k > 0.45 ? vec3(0.0) : vec3(1.0), max(s, b) * 0.7); }
    o = vec4(c, pc.p.w);
}
