#version 450
// Black or white. No light, no shadow, no gradient.
layout(location = 0) flat in float t;
layout(location = 0) out vec4 col;
void main() { col = vec4(vec3(t), 1); }
