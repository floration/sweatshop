#version 450
// Composites the scene (linear sampled) and the 640x360 pixel UI (premultiplied, nearest) onto the window.
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(set = 0, binding = 1) uniform sampler2D ui;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    vec3 s = texture(scene, uv).rgb;
    vec2 ts = vec2(textureSize(ui, 0));
    vec4 u = texelFetch(ui, clamp(ivec2(uv * ts), ivec2(0), ivec2(ts) - 1), 0);
    o = vec4(s * (1.0 - u.a) + u.rgb, 1.0);
}
