#version 450
// Texture x vertex colour (vertex lighting), black fog. Dithering to 15-bit happens later in comp.frag.
layout(set = 0, binding = 0) uniform sampler2DArray tex;
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 res; vec4 cam; } pc;
layout(location = 0) in vec2 uvP;
layout(location = 1) in vec3 uvA;
layout(location = 2) flat in float layer;
layout(location = 3) in vec4 col;
layout(location = 4) in float dist;
layout(location = 0) out vec4 o;
void main() {
    vec2 uv = mix(uvP, uvA.xy / uvA.z, pc.fog.z);
    vec3 c = texture(tex, vec3(uv, layer)).rgb * col.rgb * 2.0;   // PSX: vertex colour 128 = 1.0
    float f = clamp((dist - pc.fog.x) / max(pc.fog.y - pc.fog.x, 0.001), 0.0, 1.0);
    c *= 1.0 - f;                                                  // black fog
    o = vec4(clamp(c, 0.0, 1.0), 1.0);
}
