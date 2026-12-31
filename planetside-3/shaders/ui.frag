#version 460
layout(set = 0, binding = 0) uniform sampler2D font;
layout(set = 0, binding = 1) uniform sampler2D icons;
layout(set = 0, binding = 2) uniform sampler2D map0;
layout(set = 0, binding = 3) uniform sampler2D map1;
layout(location = 0) in vec2 U;
layout(location = 1) in vec4 C;
layout(location = 2) in flat int K;
layout(location = 0) out vec4 o;
void main() {
    vec4 c = C;
    if (K == 1) c.a *= textureLod(font, U, 0.).r;
    else if (K == 2) c *= textureLod(icons, U, 0.);
    else if (K == 3) c *= vec4(textureLod(map0, U, 0.).rgb, 1);
    else if (K == 4) c *= vec4(textureLod(map1, U, 0.).rgb, 1);
    else if (K == 5) c.a *= smoothstep(1., .92, length(U)); // disc
    else if (K == 6) c.a *= smoothstep(1., .94, length(U)) * smoothstep(.80, .86, length(U)); // ring
    o = vec4(c.rgb * c.a, c.a);
}
