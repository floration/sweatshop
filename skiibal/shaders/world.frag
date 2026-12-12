#version 450
// Texture (greyscale detail) x vertex colour, then squared-exponential fog towards the sky colour.
layout(set = 0, binding = 0) uniform sampler2DArray tex;
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 cam; vec4 extra; } pc;
layout(location = 0) in vec2 uv;
layout(location = 1) flat in float layer;
layout(location = 2) in vec4 col;
layout(location = 3) in float dist;
layout(location = 0) out vec4 o;
void main() {
    vec3 c = texture(tex, vec3(uv, layer)).rgb * col.rgb;
    float d = dist * pc.fog.w;
    float f = (1.0 - exp(-d * d)) * col.a;
    c = mix(c, pc.fog.rgb, f);
    o = vec4(clamp(c, 0.0, 1.0), 1.0);
}
