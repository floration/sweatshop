#version 460
// optics.frag - second step of a capture: out of focus spots and color fringes.
#include "photo.glsl"
layout(binding = 22) uniform sampler2D src;
layout(location = 0) out vec4 o;
void main() {
    const vec2 p = gl_FragCoord.xy, S = vec2(textureSize(src, 0)), f = (p + pc.win.xy) / pc.win.zw * 2.0 - 1.0; const vec4 s = texelFetch(src, ivec2(p), 0); const float r = s.a * pc.win.z;
    // red is drawn a little larger than blue
    const vec2 sh = f * ph.opt.x * 0.0018 * pc.win.z; const bool fringe = ph.opt.x > 0.0; if (r < 0.5 && !fringe) { o = vec4(s.rgb, 1); return; }
    const int n = r < 0.5 ? 1 : r < 4.0 ? 24 : 72; const float l = r < 0.5 ? 0.0 : copyFor(r, n); vec3 a = vec3(0);
    for (int i = 0; i < n; i++) { const vec2 q = p + (n > 1 ? spiral(i, n) * r : vec2(0)); if (fringe) a += vec3(textureLod(src, (q - sh) / S, l).r, textureLod(src, q / S, l).g, textureLod(src, (q + sh) / S, l).b); else a += textureLod(src, q / S, l).rgb; }
    o = vec4(a / float(n), 1);
}
