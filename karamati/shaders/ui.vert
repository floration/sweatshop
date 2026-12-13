#version 450
layout(location = 0) in vec2 inP;
layout(location = 1) in vec4 inC;
layout(location = 0) out vec4 vC;
void main() {
    vC = inC;
    gl_Position = vec4(inP, 0.0, 1.0);
}
