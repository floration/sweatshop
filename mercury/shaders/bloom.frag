#version 460
layout(push_constant) uniform PC { vec4 a, b; } pc;   // a.xy: size of one source texel   a.z: 0 first step down, 1 down, 2 up   a.w: gain
layout(set = 1, binding = 0) uniform sampler2D src;
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
vec3 s(float x, float y) { return textureLod(src, uv + vec2(x, y) * pc.a.xy, 0).rgb; }
void main() {
    vec3 c;
    if (pc.a.z < 1.5) { c = s(0, 0) * 0.25 + (s(-1, -1) + s(1, -1) + s(-1, 1) + s(1, 1)) * 0.125 + (s(-2, 0) + s(2, 0) + s(0, -2) + s(0, 2)) * 0.0625; if (pc.a.z < 0.5) { c = clamp(c, vec3(0), vec3(9)); float l = max(c.r, max(c.g, c.b)); c *= smoothstep(0.75, 1.9, l); } }
    else c = (s(0, 0) * 4 + (s(-1, 0) + s(1, 0) + s(0, -1) + s(0, 1)) * 2 + s(-1, -1) + s(1, -1) + s(-1, 1) + s(1, 1)) / 16 * pc.a.w;
    o = vec4(c, 1);
}
