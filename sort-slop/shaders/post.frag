#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {   // p: how blurred (a menu is open), fade, exposure, 0
    vec2 px = 1. / vec2(textureSize(sceneTex, 0)); float sc = 1. / px.y / 1080., b = p.x * 12. * sc; vec3 c = texture(sceneTex, uv).rgb, g = vec3(0); float w = 0.;
    { vec2 h = 1. / vec2(textureSize(nearTex, 0)); float z = texture(nearTex, uv).g, s = 0., k = 0.; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { vec2 q = texture(nearTex, uv + (vec2(x, y) - 1.5) * h).rg; float e = 1. / (.002 + abs(q.y - z)); s += q.x * e; k += e; } float a = s / k; c *= mix(mix(vec3(.035), vec3(1), a), vec3(1), smoothstep(1.4, 3., dot(c, vec3(.3, .59, .11)))); }
    if (b > .35) { w = 1.; for (int i = 1; i < 32; i++) { float a = float(i) * 2.39996, r = sqrt(float(i) / 32.) * b; c += min(texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * px).rgb, vec3(4)); w += 1.; } c /= w; }
    w = 0.; float ro = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715)))) * 6.2832; for (int i = 1; i < 37; i++) { float a = float(i) * 2.39996 + ro, r = sqrt(float(i) / 36.) * 30. * sc, q = 1.1 - float(i) / 36.; vec3 s = min(texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * px).rgb, vec3(4)); g += s * smoothstep(2., 5., dot(s, vec3(.3, .59, .11))) * q; w += q; } c += g / w * .10;
    float e = length((uv - .5) * vec2(1.15, 1.)); c *= 1. - .30 * smoothstep(.35, 1., e * 1.25); c = tone(c * p.z); float l = dot(c, vec3(.3, .59, .11)); c = mix(vec3(l), c, 1.06); c *= 1. - p.y;
    c += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - .5) / 255. * 3.; o = vec4(c, 1);
}
