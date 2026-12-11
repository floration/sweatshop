#version 450
// To the screen: old light turns cold and grey like an afterimage does, then tone, vignette, grain, the red of dying.
layout(set = 0, binding = 0) uniform sampler2D histT;
layout(set = 0, binding = 1) uniform sampler2D unusedT;
layout(push_constant) uniform P { vec4 a; vec4 b; } pc;   // a: time, red, grain, exposure; b: width, height
layout(location = 0) out vec4 o;
float h(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
void main() {
    vec4 v = texelFetch(histT, ivec2(gl_FragCoord.xy), 0); vec3 c = v.rgb;
    float lum = dot(c, vec3(0.3, 0.5, 0.2)); vec3 old = vec3(lum) * vec3(0.42, 0.78, 1.0) * 0.85;
    c = mix(old, c, smoothstep(0.04, 0.75, v.a));
    c = 1.0 - exp(-c * pc.a.w);
    vec2 uv = gl_FragCoord.xy / pc.b.xy; float vig = 1.0 - 0.6 * pow(length(uv - 0.5) * 1.3, 2.4); c *= clamp(vig, 0.0, 1.0);
    c = pow(max(c, vec3(0.0)), vec3(1.0 / 2.2));
    float g = h(gl_FragCoord.xy * 0.731 + vec2(fract(pc.a.x * 7.31) * 913.7, fract(pc.a.x * 3.17) * 371.3));
    c += vec3(0.010, 0.011, 0.015) + (g - 0.5) * pc.a.z;
    c = mix(c, vec3(0.45, 0.02, 0.02) * (0.4 + 0.6 * (1.0 - vig)), clamp(pc.a.y, 0.0, 1.0) * 0.55);
    o = vec4(max(c, vec3(0.0)), 1.0);
}
