#version 450
// Composites the 428x240 scene and the 640x360 UI (premultiplied) onto the window, both nearest-sampled.
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(set = 0, binding = 1) uniform sampler2D ui;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    vec3 s = texture(scene, uv).rgb;
    vec4 u = texture(ui, uv);
    o = vec4(s * (1.0 - u.a) + u.rgb, 1.0);
}
