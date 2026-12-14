#version 450
layout(location = 0) in vec2 inP;
layout(location = 1) in vec2 inT;
layout(location = 2) in vec4 inC;
layout(location = 0) out vec4 vC;
layout(location = 1) out vec2 vT;
void main() {
    vC = inC; vT = inT;
    gl_Position = vec4(inP, 0.0, 1.0);
}
