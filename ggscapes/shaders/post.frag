#version 450
layout(set=0,binding=0) uniform sampler2D scene;
layout(push_constant) uniform P { vec4 a; vec4 b; } p; // a: where the picture starts, its size. b: scene pixels per picture pixel, 1 = hangtown's look
layout(location=0) out vec4 o;
const float B[16] = float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
void main() {
    vec2 f = gl_FragCoord.xy - p.a.xy;
    ivec2 mx = ivec2(p.a.zw) - 1;
    vec3 c = vec3(0);
    if (p.b.x > 1.5) {
        ivec2 q = ivec2(f)*2;
        for (int i = 0; i < 4; i++) c += clamp(texelFetch(scene, min(q + ivec2(i&1, i>>1), mx), 0).rgb, 0.0, 1.0)*0.25;
    } else c = texelFetch(scene, min(ivec2(f*p.b.x), mx), 0).rgb;
    c = c*(1.0 + 0.10*c);
    if (p.b.y > 0.5) {
        ivec2 px = ivec2(f*p.b.x);
        float bay = (B[(px.y&3)*4 + (px.x&3)] + 0.5)/16.0 - 0.5;
        c = floor(clamp(c,0.0,1.0)*40.0 + 0.5 + bay*0.9)/40.0;
    }
    o = vec4(c, 1);
}
