#version 450
// The Panini projection, worked out at the corners of a fine grid (128 x 72). In between the picture is only read, which costs next to nothing.
// The same sums as struct Lens in src/render.h
layout(push_constant) uniform P { vec4 k; vec4 t; vec4 lim; } pc;      // k: bend sideways, bend up and down, half width and height of the screen. t: half width and height of the wide picture, how much of its image is used. lim: the last and first place in there
layout(location = 0) out vec2 vUv;
float unfold(float s, float k) { return atan(s, 1.0 + k) + asin(clamp(s * k / length(vec2(1.0 + k, s)), -1.0, 1.0)); }
void main() {
    const ivec2 N = ivec2(128, 72), C[6] = ivec2[6](ivec2(0, 0), ivec2(1, 0), ivec2(1, 1), ivec2(0, 0), ivec2(1, 1), ivec2(0, 1));
    int q = gl_VertexIndex / 6; vec2 s = vec2(ivec2(q % N.x, q / N.x) + C[gl_VertexIndex % 6]) / vec2(N) * 2.0 - 1.0;
    float a = unfold(s.x * pc.k.z, pc.k.x), c = cos(a), S = (1.0 + pc.k.x) / (pc.k.x + c), b = unfold(s.y * pc.k.w / S, pc.k.y);
    vUv = (vec2(tan(a), tan(b) / c) / pc.t.xy * 0.5 + 0.5) * pc.t.zw; gl_Position = vec4(s, 0.0, 1.0);
}
