#version 450
layout(location=0) in vec4 c; layout(location=1) out vec4 o;   // the post pass has two targets; the HUD goes only on the second
void main() { o = c; }
