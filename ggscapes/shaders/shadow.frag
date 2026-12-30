#version 450
// What the sun sees of things: only how far away they are. Water that falls and whatever glows by itself throws no shadow.
layout(location=4) flat in vec4 misc;
layout(location=5) flat in vec4 fl;
void main() {
    int mat = int(misc.x + 0.5);
    if (mat == 4 || mat == 6 || (fl.x > 0.08 && fl.x < 0.24) || fl.x > 0.5) discard;
}
