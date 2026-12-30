#version 450
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 p; } pc;
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 vNrm;
layout(location = 2) in vec2 vUv;
layout(location = 3) in vec4 vTint;
layout(location = 4) in vec3 vRel;   // from the camera: stays exact far away from the middle of the map
layout(location = 0) out vec4 o;

// Grid lines after "The Best Darn Grid Shader (Yet)" by Ben Golus. A line has a real width. It is never drawn thinner than a pixel, it gets
// fainter instead, and cells too small to see turn into the even tint they would have on average, so nothing flickers or makes patterns.
vec2 g_rel, g_cam, g_d;   // the two directions of the plane: from the camera, the camera itself, units per pixel
float lines(float cell, float wide, float px, float most) {   // wide: part of a cell. px: at least that many pixels, as long as that is no more than the part "most" of a cell
    vec2 d = g_d / cell, uv = g_rel / cell + fract(g_cam / cell), want = clamp(d * px, vec2(wide), vec2(most));
    vec2 draw = clamp(want, d, max(d, vec2(0.5))), aa = max(d, vec2(1e-6)) * 1.5, q = 1.0 - abs(fract(uv) * 2.0 - 1.0);
    vec2 l = (1.0 - smoothstep(draw - aa, draw + aa, q)) * clamp(want / draw, 0.0, 1.0);
    l = mix(l, want, clamp(d * 2.0 - 1.0, 0.0, 1.0)); return mix(l.x, 1.0, l.y);
}
float axisLine(float v, float d) { float w = max(0.25, d * 1.1), a = max(d, 1e-6) * 0.75; return 1.0 - smoothstep(w - a, w + a, abs(v)); }

void main() {
    vec3 n = normalize(vNrm), a = abs(n); vec2 g; float gs = pc.cam.w;
    if (a.z >= a.x && a.z >= a.y) { g = vPos.xy; g_rel = vRel.xy; g_cam = pc.cam.xy; } else if (a.x >= a.y) { g = vPos.yz; g_rel = vRel.yz; g_cam = pc.cam.yz; } else { g = vPos.xz; g_rel = vRel.xz; g_cam = pc.cam.xz; }
    vec3 dx = dFdx(vRel), dy = dFdy(vRel); vec3 d = sqrt(dx * dx + dy * dy); g_d = a.z >= a.x && a.z >= a.y ? d.xy : a.x >= a.y ? d.yz : d.xz;
    float small = 0.0, big = 0.0; if (pc.p.x > 0.5 || pc.p.y > 0.5) { small = lines(gs, 0.015, 1.0, 0.1); big = lines(gs * 8.0, 0.004, 1.5, 0.06); }
    if (pc.p.x > 1.5) {   // the grid around a shape being drawn: vUv is measured from its middle, p.yz is its half size, p.w how far the grid fades out past it
        float fade = 1.0 - smoothstep(0.0, 1.0, length(max(abs(vUv) - pc.p.yz, vec2(0.0))) / pc.p.w);
        o = vec4(vTint.rgb, max(small * 0.6, big * 0.95) * fade); if (o.a < 0.004) discard; return;
    }
    if (pc.p.x > 0.5) {   // the construction grid
        float far = pc.p.y, fade = pc.p.z > 0.5 ? 1.0 : 1.0 - smoothstep(far * 0.35, far, length(g_rel));
        float v = max(max(small * 0.26, big * 0.55), lines(1024.0, 0.0005, 1.8, 0.03) * 0.8); vec3 col = vec3(0.62, 0.66, 0.62); float ax = axisLine(g.y, g_d.y), ay = axisLine(g.x, g_d.x);
        col = mix(col, vec3(0.80, 0.30, 0.24), ax); v = max(v, ax * 0.9); col = mix(col, vec3(0.35, 0.70, 0.32), ay); v = max(v, ay * 0.9);
        o = vec4(col, v * fade * pc.p.w); if (o.a < 0.004) discard; return;
    }
    vec4 t = texture(tex, vUv); if (t.a < 0.5) discard; vec3 c = t.rgb;
    if (pc.p.z > 1.5) { o = vec4(c * vTint.rgb * 2.0, pc.p.w); return; }   // the light of the map, worked out before
    if (pc.p.z > 0.5) { vec3 v = normalize(-vRel); float l = 0.60 + 0.30 * dot(n, normalize(vec3(0.35, 0.55, 0.85))) + 0.16 * max(dot(n, v), 0.0); c *= l; }
    c = mix(c, c * 0.35 + vTint.rgb * 0.65, vTint.a);
    if (pc.p.y > 0.5) { vec3 q = textureLod(tex, vec2(0.5), 16.0).rgb; float k = dot(mix(q, q * 0.35 + vTint.rgb * 0.65, vTint.a), vec3(0.3, 0.6, 0.1)); /* black or white lines by the average color of the texture, or they break up on patterns */ c = mix(c, k > 0.45 ? vec3(0.0) : vec3(1.0), max(small * 0.45, big * 0.8) * 0.7); }
    o = vec4(c, pc.p.w);
}
