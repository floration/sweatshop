#version 450
// Composites the 428x240 scene and the 640x360 UI (premultiplied) onto the window, both nearest-sampled.
// Post-process PS1 dither on the scene: add a 4x4 Bayer value per scene pixel, quantize each channel to 32 levels (15-bit colour).
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(set = 0, binding = 1) uniform sampler2D ui;
layout(push_constant) uniform PC { vec4 p; } pc;   // p.x: dither on
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
const float bayer[16] = float[](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);
void main() {
    vec3 s = texture(scene, uv).rgb;
    if (pc.p.x > 0.5) {
        ivec2 px = ivec2(uv * vec2(textureSize(scene, 0))) & 3;
        float d = (bayer[px.y * 4 + px.x] + 0.5) / 16.0;   // 0..1
        s = min(floor(s * 31.0 + d), 31.0) / 31.0;
    }
    vec4 u = texture(ui, uv);
    o = vec4(s * (1.0 - u.a) + u.rgb, 1.0);
}
