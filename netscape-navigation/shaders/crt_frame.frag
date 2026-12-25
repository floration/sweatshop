#version 450
#extension GL_GOOGLE_include_directive : require
// The television itself: a plastic cabinet as a height map, lit by the room and by its own screen. Drawn over the glass, with a
// hole where the glass is. texB = glow near by, texC = glow of the whole tube.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

const float SLOPE = 0.042;                                                   // width of the rim that goes down to the glass
float box(vec2 p, vec2 h, float r) { vec2 d = abs(p) - h + r; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - r; }
float noise(vec2 p) { vec2 i = floor(p), f = fract(p); f *= f * (3.0 - 2.0 * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }

// the loudspeakers and the power button, only when the window is wide enough
struct Side { float seam, slot, area, button; };
Side sides(vec2 p) {
    float in_ = ASP + 0.150, mid = (in_ + m.cab.x) * 0.5, w = (m.cab.x - in_) * 0.5; vec2 q = vec2(abs(p.x) - mid, p.y); Side s;
    s.seam = abs(abs(p.x) - in_ + 0.012);
    s.area = box(q - vec2(0, -0.12), vec2(w - 0.055, 0.66), 0.03);
    s.slot = max((abs(fract(q.y / 0.036) - 0.5) - 0.22) * 0.036, s.area);
    s.button = p.x > 0.0 ? box(q - vec2(0, 0.76), vec2(0.075, 0.042), 0.016) : 1.0;
    return s;
}
float height(vec2 p) {
    float d = glassEdge(tubeAt(p)), t = clamp(d / SLOPE, 0.0, 1.0), h = -0.055 * pow(1.0 - t, 1.7);
    float e = clamp(1.0 + box(p, m.cab.xy, m.cab.z) / 0.03, 0.0, 1.0); h -= 0.020 * e * e;                                // rounded outside
    if (m.cab.w > 0.5) { Side s = sides(p);
        h -= 0.010 * smoothstep(0.007, 0.002, s.seam);
        h -= 0.016 * smoothstep(0.003, -0.004, s.slot);
        h += 0.011 * smoothstep(0.007, -0.004, s.button) - 0.008 * smoothstep(0.005, 0.0, abs(s.button - 0.006)); }
    return h;
}
void main() {
    vec2 p = fromMiddle(gl_FragCoord.xy); float px = 2.0 / m.pic.y; vec2 b = tubeAt(p); float d = glassEdge(b);
    float cover = smoothstep(-px, px, d); if (cover <= 0.0) { o = vec4(0); return; }
    vec3 whole = texture(texC, vec2(0.5)).rgb * m.power.w;

    // height map to surface
    float h = height(p), hx = height(p + vec2(px, 0)), hy = height(p + vec2(0, px));
    vec2 g = vec2(hx - h, hy - h) / px;
    float grain = noise(p * 260.0) + 0.5 * noise(p * 520.0 + 7.0); vec2 rough = vec2(noise(p * 260.0 + 31.0), noise(p * 260.0 + 77.0)) - 0.5;   // the texture of the mould
    vec3 n = normalize(vec3(-g + rough * 0.10, 1.0)), v = normalize(vec3(-p, m.tube.y));

    // the plastic, a little yellow after a few summers
    vec3 plastic = pow(vec3(0.865, 0.825, 0.755), vec3(2.2)) * (0.97 + 0.04 * grain) * (1.0 - 0.05 * noise(p * 2.3 + 4.0));
    float t = clamp(d / SLOPE, 0.0, 1.0), ao = mix(0.30, 1.0, smoothstep(0.0, 1.0, t));
    if (m.cab.w > 0.5) { Side s = sides(p); ao *= 1.0 - 0.80 * smoothstep(0.002, -0.006, s.slot); ao *= 1.0 - 0.45 * smoothstep(0.006, 0.0, s.seam); }

    // light: one lamp in the room, up left, and what comes back from the walls
    vec3 l = normalize(vec3(-0.42, -0.70, 0.75)), hv = normalize(l + v);
    float lit = max(dot(n, l), 0.0), up = 0.5 - 0.5 * n.y;
    vec3 c = plastic * (vec3(1.0, 0.93, 0.82) * lit * 0.62 + mix(vec3(0.11, 0.105, 0.115), vec3(0.21, 0.205, 0.215), up)) * ao;
    c += vec3(1.0, 0.93, 0.82) * pow(max(dot(n, hv), 0.0), 42.0) * 0.075 * ao;

    // light of the screen: the rim is a dull mirror for the nearest part of it, the front only gets a breath
    vec2 e = clamp(b, vec2(-1), vec2(1)), back = e - (b - e) * 1.6;
    float rim = (1.0 - t) * smoothstep(0.0, 0.10, d / SLOPE);
    vec3 near = texture(texB, clamp(back, -0.985, 0.985) * 0.5 + 0.5).rgb, far = texture(texC, clamp(e, -0.94, 0.94) * 0.5 + 0.5).rgb;
    c += (near * 0.26 + far * 0.24) * plastic * rim * m.power.w * 1.5;
    c += far * plastic * m.power.w * 0.045 * exp(-max(d - SLOPE, 0.0) * 9.0);

    // the green light
    vec2 led = p - vec2(ASP * 0.93, 1.0 + m.arc.z + SLOPE + 0.013); float ld = box(led, vec2(0.022, 0.0055), 0.004);
    c = mix(c, vec3(0.05, 0.85, 0.12) * (0.75 + 0.4 * smoothstep(0.02, 0.0, abs(led.x))), smoothstep(px, -px, ld)); c += vec3(0.0, 0.10, 0.012) * exp(-max(ld, 0.0) * 70.0);

    // the dark room behind it
    float out_ = box(p, m.cab.xy, m.cab.z);
    vec3 wall = vec3(0.010, 0.0095, 0.011) + whole * 0.010 * exp(-max(out_, 0.0) * 1.6);
    c = mix(c, wall, smoothstep(-px, px, out_));
    o = vec4(c * cover, cover);
}
