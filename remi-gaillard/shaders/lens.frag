#version 450
layout(set = 0, binding = 9) uniform sampler2D wide;
layout(push_constant) uniform P { vec4 k; vec4 t; vec4 lim; } pc;
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 o;
vec3 at(vec2 p) { return textureLod(wide, clamp(p, pc.lim.zw, pc.lim.xy), 0.0).rgb; }
void main() {
    vec2 dx = dFdx(vUv), dy = dFdy(vUv), n = vec2(textureSize(wide, 0)); float w = max(length(dx * n), length(dy * n));
    if (w < 1.3) o = vec4(at(vUv), 1.0);      // the middle: pixel for pixel
    else { dx *= 0.25; dy *= 0.25; o = vec4((at(vUv + dx + dy) + at(vUv + dx - dy) + at(vUv - dx + dy) + at(vUv - dx - dy)) * 0.25, 1.0); }      // the edges, where the wide picture is squeezed together
}
