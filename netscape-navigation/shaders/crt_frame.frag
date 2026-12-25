#version 450
#extension GL_GOOGLE_include_directive : require
// The cabinet and the room around it, drawn over the glass. Everything that never changes is in three baked pictures (crt_bake.frag):
// texA = light of the room on it, a = cover; texB = color, a = turned toward the screen; texC = how much of each of the four lamps
// arrives there, with shadows. What the screen shows comes in here. texD = light at the bezel, texE = light picture, texF = lamps.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

void main() {
    ivec2 at = ivec2(gl_FragCoord.xy); vec4 a = texelFetch(texA, at, 0); if (a.a <= 0.0) { o = vec4(0); return; }
    vec4 b = texelFetch(texB, at, 0), t = texelFetch(texC, at, 0); b.rgb *= b.rgb; t *= t * 0.25;
    vec3 e = texelFetch(texF, ivec2(0, 0), 0).rgb * t.x + texelFetch(texF, ivec2(1, 0), 0).rgb * t.y + texelFetch(texF, ivec2(0, 1), 0).rgb * t.z + texelFetch(texF, ivec2(1, 1), 0).rgb * t.w, c = a.rgb;
    if (b.a > 0.004) {
        vec2 p = fromMiddle(gl_FragCoord.xy), h = vec2(ASP, 1.0) * 0.965, m_ = clamp(p, -h, h);
        e += texture(texD, p / (vec2(ASP, 1.0) + 0.35) * 0.5 + 0.5).rgb * b.a;
        if (m.qual.x > 1.5) c += texture(texE, (m_ * 2.0 - p) / LITBOX * 0.5 + 0.5).rgb * b.a * b.a * 0.055;     // the rim is a dull mirror for the nearest part of the screen
    }
    o = vec4((c + b.rgb * e) * a.a, a.a);
}
