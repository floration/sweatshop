#version 450
// Puts the 640x360 scene and the 640x360 UI (premultiplied) on the window, nearest-sampled.
// p.x: red hurt flash at the edges, p.y: white flash, p.z: vignette, p.w: speed lines (radial smear) 0..1
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(set = 0, binding = 1) uniform sampler2D ui;
layout(push_constant) uniform PC { vec4 p; } pc;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    vec3 s = texture(scene, uv).rgb;
    vec2 c = uv - 0.5;
    float r = length(c * vec2(1.6, 1.0));
    if (pc.p.w > 0.01) {   // a short radial smear towards the centre, stronger at the edges: speed
        vec3 acc = s; float k = pc.p.w * 0.035 * smoothstep(0.25, 0.8, r);
        for (int i = 1; i < 5; i++) acc += texture(scene, 0.5 + c * (1.0 - k * float(i))).rgb;
        s = acc / 5.0;
    }
    s *= 1.0 - pc.p.z * smoothstep(0.45, 1.05, r);
    s = mix(s, vec3(0.55, 0.0, 0.02), pc.p.x * smoothstep(0.30, 0.95, r));
    s = mix(s, vec3(1.0), pc.p.y);
    vec4 u = texture(ui, uv);
    o = vec4(s * (1.0 - u.a) + u.rgb, 1.0);
}
