#version 450
// The retina. Keep whichever is brighter: what is lit right now, or a fading, slowly bleeding copy of what was.
// Alpha is freshness: 1 where this frame wrote, falling off as the afterimage ages (final.frag cools old light).
layout(set = 0, binding = 0) uniform sampler2D sceneT;
layout(set = 0, binding = 1) uniform sampler2D prevT;
layout(push_constant) uniform P { vec4 k; vec4 r; } pc;   // k: decay this frame, freshness decay, bleed; r: width, height
layout(location = 0) out vec4 o;
void main() {
    ivec2 c = ivec2(gl_FragCoord.xy), mx = ivec2(pc.r.xy) - 1;
    vec4 s = texelFetch(sceneT, c, 0), p = texelFetch(prevT, c, 0);
    vec4 nb = (texelFetch(prevT, clamp(c + ivec2(1, 0), ivec2(0), mx), 0) + texelFetch(prevT, clamp(c - ivec2(1, 0), ivec2(0), mx), 0) +
               texelFetch(prevT, clamp(c + ivec2(0, 1), ivec2(0), mx), 0) + texelFetch(prevT, clamp(c - ivec2(0, 1), ivec2(0), mx), 0)) * 0.25;
    p = mix(p, nb, pc.k.z * 0.5);
    vec3 pd = p.rgb * pc.k.x; float ls = dot(s.rgb, vec3(0.3, 0.5, 0.2)), lp = dot(pd, vec3(0.3, 0.5, 0.2));
    float age = (ls > lp && ls > 0.002) ? 1.0 : p.a * pc.k.y;
    o = vec4(max(s.rgb, pd), age);
}
