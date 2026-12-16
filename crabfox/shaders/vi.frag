#version 450
// Pass at window resolution: the N64 VI scaling the 640x360 framebuffer up to the screen (same as carpet's).
// Horizontal interpolation between two neighbouring pixels with a 5-bit fraction (vertical is nearest),
// then the VI gamma. The HUD is drawn on top of this afterwards, so text stays crisp.
layout(set=0, binding=0) uniform sampler2D fb;
layout(push_constant) uniform P { vec4 a; vec4 b; } p;   // a.xy: the internal picture's size times the whole-number scale
layout(location=0) out vec4 o;
const float GAMMA = 1.15;
void main() {
    ivec2 sz = textureSize(fb, 0);
    vec2 uv = gl_FragCoord.xy / p.a.xy;
    float x = uv.x * float(sz.x) - 0.5;
    int xb = clamp(int(floor(x)), 0, max(sz.x - 2, 0));
    int xf = int(fract(x) * 32.0);
    int y = clamp(int(uv.y * float(sz.y)), 0, sz.y - 1);
    ivec3 c0 = ivec3(texelFetch(fb, ivec2(xb, y), 0).rgb * 255.0 + 0.5);
    ivec3 c1 = ivec3(texelFetch(fb, ivec2(xb + 1, y), 0).rgb * 255.0 + 0.5);
    ivec3 r = (c0 + (((c1 - c0) * xf + ivec3(16)) >> 5)) & ivec3(255);
    vec3 col = pow(max(vec3(r) / 255.0, vec3(0.0)), vec3(1.0 / GAMMA));
    o = vec4(col, 1.0);
}
