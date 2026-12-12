#version 450
layout(set = 0, binding = 0) uniform sampler2D font;
layout(location = 0) in vec2 tuv;
layout(location = 1) in vec4 c;
layout(location = 0) out vec4 o;
void main() {
    if (tuv.x < 0.0) { o = c; return; }
    o = vec4(c.rgb, c.a * texture(font, tuv).r);
}
