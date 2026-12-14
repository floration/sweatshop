#version 450
// uv.x < 0 means a flat shape; otherwise sample the GDI-baked font atlas for coverage.
layout(set = 0, binding = 0) uniform sampler2D font;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 col;
layout(location = 0) out vec4 o;
void main() {
    float a = uv.x < 0.0 ? 1.0 : texture(font, uv).r;
    o = vec4(col.rgb, col.a * a);
}
