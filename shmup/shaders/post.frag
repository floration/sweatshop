#version 450
// The 640x480 scene, blown up to the window: sharp bilinear (whole pixels stay crisp, edges get one soft texel so
// odd sizes don't shimmer), letterboxed in dark leather, with a warm vignette and the bomb flash.
layout(location = 0) in vec2 uv;
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(push_constant) uniform PC { vec2 win; vec2 off; float scale; float flash; float time; float pad; } pc;
layout(location = 0) out vec4 o;
void main() {
    vec2 sz = vec2(640.0, 480.0);
    vec2 sp = (gl_FragCoord.xy - pc.off) / pc.scale;
    if (sp.x < 0.0 || sp.y < 0.0 || sp.x >= sz.x || sp.y >= sz.y) {
        vec2 q = floor(gl_FragCoord.xy / 3.0);
        float n = fract(sin(dot(q, vec2(12.9898, 78.233))) * 43758.5453);
        o = vec4(vec3(0.05, 0.025, 0.015) * (0.85 + 0.3 * n), 1.0); return;
    }
    vec2 base = floor(sp - 0.5), f = sp - 0.5 - base;
    f = clamp((f - 0.5) * pc.scale + 0.5, 0.0, 1.0);
    vec3 c = texture(scene, (base + 0.5 + f) / sz).rgb;
    vec2 d = sp / sz - 0.5;
    float v = smoothstep(0.85, 0.35, length(d * vec2(1.0, 1.15)));
    c *= mix(vec3(0.78, 0.66, 0.58), vec3(1.0), v);
    c = mix(c, vec3(1.0, 0.95, 0.85), clamp(pc.flash, 0.0, 1.0));
    o = vec4(c, 1.0);
}
