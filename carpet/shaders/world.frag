#version 450
layout(set=0, binding=0) uniform sampler2D tex;   // nearest sampling: the filtering is done by hand below
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 fogc; } pc;
layout(location=0) in vec4 c;
layout(location=1) in vec2 t;
layout(location=2) in float fogf;
layout(location=0) out vec4 o;
// misc.x = alpha-test threshold (opaque pass)

// N64 3-point texture filtering (after the EmuTalk / godot-n64-shader-demo version):
// three texels blended on whichever triangle of the texel square the sample falls in.
vec4 n64Filter(vec2 uv) {
    vec2 sz = vec2(textureSize(tex, 0));
    vec2 pa = vec2(1.0 / sz.x, 0.0), pb = vec2(0.0, 1.0 / sz.y), pc2 = pa + pb;
    vec2 uvc = uv - 0.5 / sz;
    vec4 d = texture(tex, uvc);
    vec4 a = texture(tex, uvc + pa);
    vec4 b = texture(tex, uvc + pb);
    vec4 cc = texture(tex, uvc + pc2);
    vec2 f = fract(uvc * sz);
    float k = step(1.0, f.x + f.y);
    vec4 lo = d + f.x * (a - d) + f.y * (b - d);
    vec4 hi = cc + (1.0 - f.x) * (b - cc) + (1.0 - f.y) * (a - cc);
    return mix(lo, hi, k);
}

void main() {
    bool additive = c.a < 0.0;
    vec4 col = vec4(c.rgb, abs(c.a));
    if (t.x >= 0.0) col *= n64Filter(t);
    if (col.a < max(pc.misc.x, 0.004)) discard;
    if (additive) col.rgb *= 1.0 - fogf;
    else col.rgb = mix(col.rgb, pc.fogc.rgb, fogf);
    o = vec4(col.rgb * col.a, additive ? 0.0 : col.a);
}
