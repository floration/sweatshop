#version 460
layout(push_constant) uniform PC { vec4 a, b; } pc;   // a: time, exposure, fade to black, blur   b.x: tired, b.y: hurt
layout(set = 1, binding = 0) uniform sampler2D src; layout(set = 1, binding = 1) uniform sampler2D bloomT;
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
vec3 tone(vec3 x) { x *= 0.62; return clamp(x * (2.51 * x + 0.03) / (x * (2.43 * x + 0.59) + 0.14), 0, 1); }
float h(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233)) + pc.a.x) * 43758.5453); }
void main() {
    vec2 c = uv - 0.5; vec3 x = textureLod(src, uv, 0).rgb; float bl = pc.a.w;
    if (bl > 0.01) { vec2 px = 1.0 / textureSize(src, 0) * bl * 9; vec3 s = x; for (int i = 0; i < 12; i++) { float a = i * 2.399, r = sqrt((i + 1) / 12.0); s += textureLod(src, uv + vec2(cos(a), sin(a)) * r * px, 0).rgb; } x = s / 13; }
    x += textureLod(bloomT, uv, 0).rgb * 0.10; x *= pc.a.y; float v = dot(c, c); x *= 1 - v * (0.75 + 1.1 * pc.b.x); x = mix(x, x * vec3(1.0, 0.25, 0.2), pc.b.y * (0.3 + v * 2));
    x = tone(x); float l = dot(x, vec3(0.3, 0.6, 0.1)); x = mix(vec3(l), x, 0.98 - 0.30 * pc.b.x); x = mix(x, x * vec3(1.03, 1.0, 0.94), smoothstep(0.3, 0.9, l)); x = pow(x, vec3(1 / 2.2)); x += (h(gl_FragCoord.xy) - 0.5) * 0.022; o = vec4(x * (1 - pc.a.z), 1);
}
