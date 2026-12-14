#version 450
// Final composite: scene + bloom, speed zoom-blur, chromatic aberration on impacts, grading, vignette, grain, flashes.
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(set = 0, binding = 1) uniform sampler2D bloom;
layout(push_constant) uniform PC { vec4 a; vec4 flash; vec4 fx; vec4 g; } pc;
// a: w, h, time, bloom strength   flash: rgb, amount   fx: aberration, vignette, grain, zoom blur   g: saturation, contrast, exposure, -
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    vec2 d = uv - 0.5;
    vec3 c;
    if (pc.fx.w > 0.0005) {
        vec3 acc = vec3(0.0);
        for (int i = 0; i < 10; i++) { float s = 1.0 - pc.fx.w * float(i) / 10.0; acc += texture(scene, 0.5 + d * s).rgb; }
        c = acc / 10.0;
    } else c = texture(scene, uv).rgb;
    if (pc.fx.x > 0.0001) {
        c.r = texture(scene, uv + d * pc.fx.x).r;
        c.b = texture(scene, uv - d * pc.fx.x).b;
    }
    c += texture(bloom, uv).rgb * pc.a.w;
    c *= pc.g.z;
    c = min(c, vec3(1.0));
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(l), c, pc.g.x);
    c = clamp((c - 0.5) * pc.g.y + 0.5, 0.0, 1.0);
    float v = smoothstep(0.35, 0.95, length(d * vec2(pc.a.x / pc.a.y, 1.0)) * 0.85);
    c *= 1.0 - pc.fx.y * v;
    float n = fract(sin(dot(uv * pc.a.xy + fract(pc.a.z * 7.13) * 97.0, vec2(12.9898, 78.233))) * 43758.5453);
    c += (n - 0.5) * pc.fx.z;
    c = mix(c, pc.flash.rgb, clamp(pc.flash.a, 0.0, 1.0));
    o = vec4(clamp(c, 0.0, 1.0), 1.0);
}
