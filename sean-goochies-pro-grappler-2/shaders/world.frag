#version 450
layout(set = 0, binding = 0) uniform sampler2DArray tex;
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 res; vec4 cam; } pc;
layout(location = 0) in vec2 uvP;
layout(location = 1) noperspective in vec2 uvA;
layout(location = 2) flat in float layer;
layout(location = 3) in vec4 col;
layout(location = 4) in float dist;
layout(location = 0) out vec4 o;
const float bayer[16] = float[](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);
void main() {
    vec2 uv = mix(uvP, uvA, pc.fog.z);
    vec3 c = texture(tex, vec3(uv, layer)).rgb * col.rgb * 2.0;   // PSX: vertex colour 128 = 1.0
    float f = clamp((dist - pc.fog.x) / max(pc.fog.y - pc.fog.x, 0.001), 0.0, 1.0);
    c *= 1.0 - f;                                                  // black fog
    ivec2 p = ivec2(gl_FragCoord.xy) & 3;
    float d = pc.res.z > 0.5 ? bayer[p.y * 4 + p.x] / 16.0 - 0.5 : 0.0;
    float L = pc.res.w;                                            // 31 = 15-bit colour
    c = floor(c * L + 0.5 + d) / L;
    o = vec4(clamp(c, 0.0, 1.0), 1.0);
}
