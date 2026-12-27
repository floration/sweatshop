#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {   // p: blur, evening, fade, 0
    vec2 px = 1.0 / vec2(textureSize(sceneTex, 0)); float b = p.x * 9.0 * (1.0 / px.y / 1080.0); vec3 c = texture(sceneTex, uv).rgb;
    if (b > .35) { float w = 1.0; for (int i = 1; i < 28; i++) { float a = float(i) * 2.39996, r = sqrt(float(i) / 28.0) * b; c += min(texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * px).rgb, vec3(4)); w += 1.0; } c /= w; }
    c *= 1.0 - .34 * smoothstep(.5, 1.0, length((uv - .5) * vec2(1.15, 1.0)) * 1.25); c = tone(c * .98); float g = dot(c, vec3(.3, .59, .11)); c = mix(vec3(g), c, 1.06) * (1.0 - p.z);
    c += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - .5) / 255.0; o = vec4(c, 1);
}
