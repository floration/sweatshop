#version 450
// The 720p HUD layer laid over the finished picture, softened like the game behind it (goochie: "apply more blur to
// the ui then because the res is higher"). A wide horizontal smear like the N64 VI's, a lighter vertical one.
// The layer holds premultiplied colour, so it's blended with ONE, ONE_MINUS_SRC_ALPHA.
layout(set=0, binding=0) uniform sampler2D ui;
layout(push_constant) uniform P { vec4 a; vec4 b; } p;   // a.xy: window size, a.zw: the UI layer's size
layout(location=0) out vec4 o;
void main() {
    vec2 uv = gl_FragCoord.xy / p.a.xy, px = 1.0 / p.a.zw;
    const float HW[5] = float[5](1.0, 3.0, 4.0, 3.0, 1.0);
    vec4 s = vec4(0.0); float tw = 0.0;
    for (int i = 0; i < 5; i++) for (int j = 0; j < 3; j++) {
        float w = HW[i] * (j == 1 ? 2.0 : 1.0);
        s += texture(ui, uv + vec2(float(i - 2) * 1.1 * px.x, float(j - 1) * 0.6 * px.y)) * w; tw += w;
    }
    o = s / tw;
}
