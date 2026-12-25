#version 450
// The monitor: a slightly bulging tube in a beige case. main.cpp's toPic() bends the mouse with the same formula.
layout(set = 0, binding = 0) uniform sampler2D pic;
layout(push_constant) uniform PC { vec2 win, off, size; float crt, time, bend, on; } pc;
layout(location = 0) out vec4 o;
const vec2 RES = vec2(1024.0, 768.0);

vec3 fetch(vec2 uv) {           // sharp pixels, but with soft seams, so any window size looks even
    vec2 p = uv * RES, k = max(pc.size / RES, vec2(1.0)), f = fract(p) - 0.5, r = 0.5 - 0.5 / k;
    return texture(pic, (floor(p) + 0.5 + (f - clamp(f, -r, r)) * k) / RES).rgb;
}
float hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }

void main() {
    vec2 q = (gl_FragCoord.xy - pc.off) / pc.size * 2.0 - 1.0;
    vec2 b = q * (1.0 + pc.bend * q.yx * q.yx);
    vec2 uv = b * 0.5 + 0.5;
    float px = 2.0 / pc.size.y;
    vec2 a = abs(b); float asp = pc.size.x / pc.size.y;
    vec2 d2 = vec2((a.x - 1.0) * asp, a.y - 1.0);
    float r = 0.035 * pc.crt, d = length(max(d2 + r, 0.0)) + min(max(d2.x, d2.y) + r, 0.0) - r;   // distance from the edge of the glass
    if (pc.crt < 0.5) { o = vec4(d < 0.0 ? fetch(uv) : vec3(0.0), 1); return; }
    vec3 c = vec3(0);
    if (d < px) {
        c = fetch(clamp(uv, 0.0, 1.0));
        vec2 t = 1.4 / RES; vec3 g = vec3(0);
        for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) g += texture(pic, uv + vec2(i, j) * t).rgb;
        c = c * 0.93 + g / 9.0 * 0.1;
        float k = pc.size.y / RES.y;                                    // scanlines only when there are enough pixels to draw them
        float line = 0.5 + 0.5 * cos(uv.y * RES.y * 6.28318); c *= 1.0 - 0.13 * smoothstep(1.2, 2.0, k) * line;
        float v = 1.0 - 0.16 * dot(b * b, b * b) * 0.5; c *= v;
        c += (hash(gl_FragCoord.xy + pc.time) - 0.5) * 0.012;
        c += 0.022 * smoothstep(0.9, 0.0, length(q - vec2(-0.55, -0.7)));   // the lamp in the room
        c *= pc.on;
        c *= smoothstep(px, -px, d);
    }
    if (d > -px) {                                                      // the case
        float t = d * 9.0; vec3 bei = vec3(0.80, 0.765, 0.675);
        float lip = smoothstep(0.0, 0.42, t);
        float side = clamp(dot(normalize(max(d2 + r, 0.0) * sign(b) + vec2(0.0001)), vec2(0.35, 0.8)), -1.0, 1.0);
        vec3 inner = bei * (0.34 + 0.22 * smoothstep(0.0, 1.0, b.y) * smoothstep(-0.05, 0.05, d2.y - d2.x) + 0.1 * side);
        vec3 outer = bei * (0.97 - 0.10 * q.y) + (hash(floor(gl_FragCoord.xy * 0.5)) - 0.5) * 0.022;
        vec3 k = mix(inner, outer, lip);
        k += 0.12 * smoothstep(0.10, 0.0, abs(t - 0.47)) * mix(-0.6, 1.0, smoothstep(-1.0, 1.0, b.y));
        vec2 led = (gl_FragCoord.xy - vec2(pc.off.x + pc.size.x * 0.955, pc.off.y + pc.size.y * 1.024)) / pc.size.y;
        float l = max(abs(led.x) - 0.012, abs(led.y) - 0.0035); k = mix(k, vec3(0.25, 0.95, 0.35), smoothstep(px, 0.0, l)); k += vec3(0.0, 0.12, 0.02) * exp(-max(l, 0.0) * 160.0);
        c = mix(c, k, smoothstep(-px, px, d));
    }
    o = vec4(c, 1);
}
