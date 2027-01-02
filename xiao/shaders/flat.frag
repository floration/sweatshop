#version 450
// Flat. No light, no shadow, no gradient. 0 is black, 1 is white, 2 to 4 are the colors of the classes.
layout(location = 0) flat in float t;
layout(location = 0) out vec4 col;
void main() {
    vec3 c = vec3(t);
    if (t > 1.5) c = t < 2.5 ? vec3(.86, .09, .09) : t < 3.5 ? vec3(.09, .30, .90) : vec3(.07, .58, .20);
    col = vec4(c, 1);
}
