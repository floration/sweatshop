#version 450
// post.frag - glare, tone curve, vignette, and the interface as panes of frosted glass over the picture
layout(binding = 4) uniform sampler2D hdr;
layout(binding = 5) uniform sampler2D ui;
layout(push_constant) uniform PC { vec4 res; ivec4 fr; } pc;   // res: w h exposure bloom, fr: ui scale, hide ui, -, -
layout(location = 0) out vec4 o;
vec3 soft(vec2 uv, float l) { vec2 e = exp2(l) / pc.res.xy * 0.75; return (textureLod(hdr, uv + e, l).rgb + textureLod(hdr, uv - e, l).rgb + textureLod(hdr, uv + vec2(e.x, -e.y), l).rgb + textureLod(hdr, uv + vec2(-e.x, e.y), l).rgb) * 0.25; }
vec3 tone(vec3 x) { x *= pc.res.z; mat3 a = mat3(0.59719, 0.076, 0.0284, 0.35458, 0.90834, 0.13383, 0.04823, 0.01566, 0.83777), b = mat3(1.60475, -0.10208, -0.00327, -0.53108, 1.10813, -0.07276, -0.07367, -0.00605, 1.07602); x = a * x; x = (x * (x + 0.0245786) - 0.000090537) / (x * (0.983729 * x + 0.4329510) + 0.238081); return pow(clamp(b * x, 0.0, 1.0), vec3(1.0 / 2.2)); }
void main() {
    vec2 uv = gl_FragCoord.xy / pc.res.xy; vec3 c = textureLod(hdr, uv, 0.0).rgb, g = vec3(0); float w = 0.0;
    for (int k = 1; k < 7; k++) { float a = exp2(-float(k) * 0.55); g += soft(uv, float(k)) * a; w += a; }
    c = mix(c, g / w, 0.1 * pc.res.w); vec2 v = uv - 0.5; c *= 1.0 - dot(v, v) * 0.45; c = tone(c);
    if (pc.fr.y == 0) {
        vec4 u = texelFetch(ui, ivec2(gl_FragCoord.xy) / pc.fr.x, 0);
        if (u.a > 0.0) { if (u.a > 0.3 && u.a < 0.995) c = tone(soft(uv, 5.0) * 0.6 + soft(uv, 6.0) * 0.4); c = mix(c, u.rgb, u.a); }
    }
    c += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - 0.5) / 255.0; o = vec4(c, 1);
}
