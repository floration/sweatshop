#version 450
#extension GL_GOOGLE_include_directive : require
// The cabinet and the room around it, drawn over the glass. Everything that never changes is in three baked pictures (crt_bake.frag):
// texA = light of the room on it, a = cover; texB = color, a = turned toward the screen; texC = how much of each of the four lamps
// arrives there, with shadows. What the screen shows comes in here. texD = light at the bezel, texE = light picture, texF = lamps.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

vec3 lampOf(int x, int y) { return texelFetch(texF, ivec2(x, y), 0).rgb; }

void main() {
    ivec2 at = ivec2(gl_FragCoord.xy);
    vec4 baked = texelFetch(texA, at, 0), surface = texelFetch(texB, at, 0), reach = texelFetch(texC, at, 0);
    if (baked.a <= 0.0) { o = vec4(0); return; }
    vec3 color = surface.rgb * surface.rgb, own = baked.rgb;            // both pictures hold roots
    reach *= reach * 0.25;
    float rim = surface.a;

    vec3 light = lampOf(0, 0) * reach.x + lampOf(1, 0) * reach.y + lampOf(0, 1) * reach.z + lampOf(1, 1) * reach.w;
    if (rim > 0.004) {
        vec2 p = fromMiddle(gl_FragCoord.xy), h = vec2(ASP, 1.0) * 0.965, nearest = clamp(p, -h, h);
        light += texture(texD, p / (vec2(ASP, 1.0) + 0.35) * 0.5 + 0.5).rgb * rim;
        if (m.qual.x > 1.5) own += texture(texE, (nearest * 2.0 - p) / LITBOX * 0.5 + 0.5).rgb * rim * rim * m.wear.y * m.lamp.w;   // the rim is a dull mirror for the nearest part of the screen
    }
    o = vec4((own + color * light * m.lamp.w) * baked.a, baked.a);
}
