#version 450
// evens out the grain of ao.frag: its pattern repeats every four texels, so the mean of four by four has none of it. Only over texels on the same thing
layout(set = 0, binding = 15) uniform sampler2D raw;
layout(location = 0) out vec2 o;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy), hi = textureSize(raw, 0) - 1; float z = texelFetch(raw, p, 0).g, s = 0.0, w = 0.0;
    for (int y = -2; y < 2; y++) for (int x = -2; x < 2; x++) { vec2 t = texelFetch(raw, clamp(p + ivec2(x, y), ivec2(0), hi), 0).rg; float e = max(0.02, 1.0 - abs(t.g - z) / (0.03 + 0.025 * z)); s += t.r * e; w += e; } o = vec2(s / w, z);
}
