#version 450
// Pass at window resolution: the N64 VI scaling the 16-bit picture up to the screen (as in crabfox and carpet).
// Horizontal interpolation between two neighbouring pixels with a 5-bit fraction (vertical is nearest), then the VI
// gamma. The paper UI, drawn on its own layer of up to 900 lines, is laid over the top through a soft blur that is
// wider sideways than up and down, so it sits with the low-res picture without going chunky.
layout(set=0, binding=0) uniform sampler2D fb;
layout(set=0, binding=1) uniform sampler2D ui;
layout(push_constant) uniform P { vec4 a; vec4 b; } p;   // a.xy: output size
layout(location=0) out vec4 o;
const float GAMMA = 1.15;
void main() {
    vec2 uv = gl_FragCoord.xy / p.a.xy;
    if (p.b.x > 0.5) { vec4 u = texture(ui, uv); o = vec4(texelFetch(fb, ivec2(gl_FragCoord.xy), 0).rgb * (1.0 - u.a) + u.rgb, 1.0); return; }   // normal graphics: already full size, and a sharp UI
    ivec2 sz = textureSize(fb, 0);
    float x = uv.x * float(sz.x) - 0.5;
    int xb = clamp(int(floor(x)), 0, max(sz.x - 2, 0));
    int xf = int(fract(x) * 32.0);
    int y = clamp(int(uv.y * float(sz.y)), 0, sz.y - 1);
    ivec3 c0 = ivec3(texelFetch(fb, ivec2(xb, y), 0).rgb * 255.0 + 0.5);
    ivec3 c1 = ivec3(texelFetch(fb, ivec2(xb + 1, y), 0).rgb * 255.0 + 0.5);
    ivec3 r = (c0 + (((c1 - c0) * xf + ivec3(16)) >> 5)) & ivec3(255);
    vec3 col = pow(max(vec3(r) / 255.0, vec3(0.0)), vec3(1.0 / GAMMA));
    // the UI layer (premultiplied), softened
    vec2 t = 1.0 / vec2(textureSize(ui, 0));
    vec4 u = texture(ui, uv) * 0.4
           + (texture(ui, uv + vec2(t.x * 0.9, 0.0)) + texture(ui, uv - vec2(t.x * 0.9, 0.0))) * 0.2
           + (texture(ui, uv + vec2(0.0, t.y * 0.5)) + texture(ui, uv - vec2(0.0, t.y * 0.5))) * 0.1;
    col = col * (1.0 - u.a) + u.rgb;
    o = vec4(col, 1.0);
}
