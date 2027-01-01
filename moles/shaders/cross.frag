#version 450
// The same crosshair as drawCursor in src\game.h: four bars of 5x1 with a gap in the middle and a dark edge around each
layout(push_constant) uniform P { vec4 dark, bright; vec2 at, screen; float size; } p;
layout(location = 0) out vec4 o;
void main() {
    ivec2 c = abs(ivec2(floor((gl_FragCoord.xy - p.at) / p.size)));   // 0, 0 is the pixel in the middle
    int far = max(c.x, c.y), off = min(c.x, c.y);
    if (off == 0 && far >= 3 && far <= 7) o = p.bright; else if (off <= 1 && far >= 2) o = p.dark; else discard;
}
