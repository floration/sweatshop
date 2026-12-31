#version 460
layout(location = 0) in vec4 pos; // xy place in pixels, zw in the picture
layout(location = 1) in vec4 col;
layout(location = 2) in float kind;
layout(location = 0) out vec2 oU;
layout(location = 1) out vec4 oC;
layout(location = 2) out flat int oK;
layout(push_constant) uniform Push { vec2 size; } pc;
void main() {
    gl_Position = vec4(pos.xy / pc.size * 2. - 1., 0, 1);
    oU = pos.zw, oC = col, oK = int(kind + .5);
}
