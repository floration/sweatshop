#version 450
layout(set = 0, binding = 1) uniform sampler2D font;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 col;
layout(location = 0) out vec4 o;
void main() {
    o = vec4(col.rgb, col.a * texture(font, uv).r);
}
