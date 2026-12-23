#version 460
layout(location = 0) in vec2 Y;
void main() {
    if (Y.x > Y.y) discard;
}
