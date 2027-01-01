#version 450
#include "common.glsl"
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 3) in float vD;
layout(location = 0) out vec4 o;
#include "shore.glsl"
void main() {
    float t = u.cam.w, d = vD, dist = length(vP - u.cam.xyz), near_ = smoothstep(70.0, 12.0, dist); vec2 p = vP.xz, r = ripple(p), big = ripple(p * 0.31 + 5.0), w = r * 0.10 + big * 0.16;      // the ripples push the painted water around
    vec3 a = texture(tex, vec3((p + w) / 2.6 + vec2(t * 0.012, t * 0.008), float(L_WATER))).rgb, b = texture(tex, vec3((p.yx - w) / 3.7 - vec2(t * 0.010, 0.0), float(L_WATER))).rgb, f = texture(tex, vec3((p + w * 3.0) / 13.0 + vec2(t * 0.004, 0), float(L_WATER))).rgb;
    vec3 c = mix(max(a, b * 0.9), f, smoothstep(18.0, 45.0, dist)); c = mix(c, mix(pal(0x13c5b5u), pal(0x4884fcu), 0.45), smoothstep(50.0, 210.0, dist)); c = mix(c * vec3(1.15, 1.25, 1.1), c * vec3(0.72, 0.86, 1.0), smoothstep(0.2, 2.2, d)); c = mix(c, dot(c, vec3(0.3, 0.6, 0.1)) * vec3(0.80, 1.0, 1.05), u.skyA.w * 0.45); if (isAt(SWAMP)) c = mix(c, dot(c, vec3(0.3, 0.6, 0.1)) * vec3(0.84, 1.0, 0.72), 0.72) * 0.72; if (isAt(CAVE)) c = mix(c * 0.55, pal(0x188163u) * 0.8, 0.35); bool pond_ = isAt(DESERT); if (pond_) { r *= 0.45; big *= 0.45; c = mix(dot(c, vec3(0.3, 0.6, 0.1)) * vec3(0.55, 1.0, 0.80), mix(pal(0x188163u), pal(0x0ba0a7u), 0.45) * mix(0.62, 0.40, smoothstep(0.2, 1.4, d)), 0.80); } /* still, and green with depth */ float drops = 0.0; if (u.wx.x > 0.05 && dist < 24.0) { drops = rings(p, t) * u.wx.x; c += drops * 0.16 * u.skyC.w; }
    vec3 n = normalize(vec3(r.x * 0.16 + big.x * 0.10, 1.0, r.y * 0.16 + big.y * 0.10)), v = normalize(u.cam.xyz - vP); float sh = shadow(vP, vec3(0, 1, 0));
    vec3 q = lit(c, n, vP, 1.0, 0.0, 0.0, sh); float al = mix(0.40, 0.90, smoothstep(0.0, 1.3, d)); al = max(al, max(smoothstep(12.0, 60.0, dist), smoothstep(1.1, 2.3, d * mix(1.0, 0.5 / max(v.y, 0.12), 0.6))));if (pond_) al = max(al, mix(0.55, 0.96, smoothstep(0.1, 0.8, d)));      // there is no ground under the deep parts
    // the sky lies in it, bent by the ripples: the same clouds as above, painted, never the real thing
    vec3 k = reflect(-v, normalize(mix(vec3(0, 1, 0), n, 0.35 + 0.65 * near_))); k.y = abs(k.y); float e = asin(clamp(k.y, 0.0, 1.0)) * 57.2958, fr = 0.03 + 0.62 * pow(1.0 - max(dot(n, v), 0.0), 4.0); vec3 sky = mix(u.skyA.rgb, u.skyB.rgb, smoothstep(-1.0, 32.0, e)); vec2 cl = texture(fx, vec3(vec2(atan(k.x, -k.z) * 0.8 + t * 0.0022, e * 0.021), 1.0)).ga; sky = mix(sky, vec3(1.0) * dot(u.skyA.rgb, vec3(0.34, 0.6, 0.12)), smoothstep(0.50, 0.68, cl.x) * 0.55 * smoothstep(3.0, 14.0, e)); sky *= sky;
    q = mix(q, sky, fr * (1.0 - 0.5 * u.hazeC.w)); al = max(al, fr);
    // glitter: only where a ripple tilts the right way, and only for a blink
    vec3 h = normalize(u.sun.xyz + v); float g = texture(fx, vec3(p * 0.55 + r * 0.05 + vec2(t * 0.02, -t * 0.013), 0.0)).a * texture(fx, vec3(p.yx * 0.47 - vec2(t * 0.017, t * 0.022), 0.0)).a, s = pow(max(dot(normalize(n + vec3(r.x, 0.0, r.y) * 0.12), h), 0.0), 60.0); g = smoothstep(0.34, 0.50, g) * (0.25 + 2.2 * s) * smoothstep(40.0, 14.0, dist) + s * 0.10; g *= sh * (1.0 - 0.8 * smoothstep(0.35, 0.9, u.skyA.w)); q += u.sunC.rgb * g * 0.9; al = max(al, min(g, 1.0));
    // the water starts as nothing at all and gets thicker with the depth. The same foam lies on the sand below, see ground.frag
    if (d < 0.9 && !pond_) q = mix(q, lit(vec3(0.90, 0.96, 0.92), vec3(0, 1, 0), vP, 1.0, 0.0, 0.0, sh), shore(p, d).x); al *= pow(smoothstep(-0.02, 0.75, d), 0.8); o = vec4(tone(haze(q, vP)), al);
}
