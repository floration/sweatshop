#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 0, binding = 2) uniform sampler2D scene;
layout(location = 0) in vec2 ndc;
layout(location = 0) out vec4 o;
// pc.p: x fade to black, y fear, z time, w how much of you has been taken
void main() {
    vec2 uv = ndc * 0.5 + 0.5; float fear = pc.p.y, t = pc.p.z, tk = pc.p.w; vec2 d = uv - 0.5; float r2 = dot(d, d);
    float tear = step(0.985 - fear * 0.05, hash21(vec2(floor(uv.y * 90.0), floor(t * 12.0)))) * fear; uv.x += tear * 0.02 * (hash21(vec2(floor(t * 20.0), 2.0)) - 0.5) * 2.0;
    uv += d * r2 * (0.02 + fear * 0.05) * sin(t * 2.1) * fear; uv = mix(uv, vec2(0.5 + (uv.x - 0.5) * (1.0 - tk * 0.85), uv.y), tk);
    float ca = (0.0012 + 0.006 * fear + 0.02 * tk) * (0.3 + r2 * 4.0);
    vec3 c = vec3(texture(scene, uv + d * ca).r, texture(scene, uv).g, texture(scene, uv - d * ca).b);
    // a little bloom from the brightest things
    vec3 b = vec3(0.0); for (int i = 0; i < 12; i++) { float a = float(i) * 2.399963, r = sqrt(float(i) + 0.5) * 0.0065; vec3 s = texture(scene, uv + vec2(cos(a), sin(a) * 1.7) * r).rgb; b += max(s - 0.45, 0.0); } c += b * 0.05;
    c = 1.0 - exp(-c * 1.75); c = pow(c, vec3(1.0 / 2.2)); float lum = dot(c, vec3(0.3, 0.55, 0.15)); c = mix(vec3(lum), c, 0.92 - 0.5 * fear); c *= mix(vec3(1.0), vec3(1.12, 0.86, 0.82), fear);
    float vig = smoothstep(0.95, 0.18, length(d) * (1.0 + fear * 0.5)); c *= mix(0.45, 1.0, vig);
    float g = hash21(floor(gl_FragCoord.xy / 1.5) + fract(t * 7.13) * 91.7) - 0.5; c += g * (0.028 + 0.06 * fear) * (1.1 - lum);
    c *= 1.0 - pc.p.x; o = vec4(c, 1.0);
}
