#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The coat is painted on in the resting pose, so any cat is only a handful of numbers (coats.h).
layout(location = 0) in vec3 P; layout(location = 1) in vec3 Ni; layout(location = 2) in vec3 R; layout(location = 3) flat in uint K; layout(location = 4) in vec3 RN; layout(location = 0) out vec4 o;
#define CO(i) bone[COAT + i]
float aa(float d) { float w = fwidth(d) + 1e-6; return clamp(.5 - d / w, 0., 1.); }   // 1 inside
float el(vec3 p, vec3 c, vec3 r) { return length((p - c) / r) - 1.; }
void main() {
    vec3 N = normalize(Ni), r = R, c; float ax = abs(r.x), rough = .36, coat = .60, ao = openSky(P, N) * .6 + .4; vec4 a = CO(4), b = CO(5); float wob = (vn(r * 60.) - .5) * .010 + (vn(r * 25. + 9.) - .5) * .014;
    const vec3 base = CO(0).rgb, dark = CO(1).rgb, white = CO(2).rgb; vec3 eyeC = CO(7).xyz, nose = CO(8).xyz; float px = length(fwidth(r)) * 60.;
    float isTail = step(r.z, -.178) * step(.19, r.y), head = smoothstep(.195, .225, r.z + (r.y - .25) * .6);
    if (K == 0u || K == 4u) {
        c = base;
        // patches (calico, cow)
        if (b.z > 0.) { float n = vn(r * vec3(13, 11, 9) + b.w * 17.) + wob * 4.; c = mix(c, dark, aa((.56 - n) * .1)); n = vn(r * vec3(12, 10, 10) + 40. + b.w * 11.) + wob * 4.; if (b.z > 1.5) c = mix(c, CO(9).rgb, aa((.60 - n) * .1)); }
        // stripes: hoops on the body, rings on the tail and legs, an M on the forehead
        if (a.x > 0.) {
            float t = 0.; float bz = r.z + wob * 1.3 + (r.y - .2) * .12 * sign(r.z); float hoop = sin(bz * 128.) - .28 - 1.3 * smoothstep(.17, .115, r.y) - 2. * head - 2. * smoothstep(.45, .8, -RN.z) * step(r.z, -.12); t = max(t, aa(-hoop * .01) * (1. - isTail)); float ring = sin(r.z * 135. + 1.) - .15; if (isTail > .5) t = max(aa(-ring * .01), step(r.z, -.455)); float leg = sin(r.y * 175. + wob * 60.) - .45; if (r.y < .135 && isTail < .5) t = max(t, aa(-leg * .01) * step(.036, r.y));
            float spine = aa(ax - .010 - wob * .5) * step(.20, r.y) * (1. - head) * step(r.z, .16) * (1. - isTail); t = max(t, spine);
            if (head > .5) { float hy = r.y - eyeC.y; float m = cos(ax * 330.) - .25 - 3. * smoothstep(.030, .020, hy) - 3. * smoothstep(.040, .046, ax) - 2. * smoothstep(.235, .20, r.z); t = aa(-m * .01); float ck = sin((r.y + (r.z - .28) * .55) * 260. + 1.) - .35 - 4. * (1. - smoothstep(.041, .047, ax)) - 4. * smoothstep(-.004, .006, hy) - 3. * smoothstep(-.050, -.060, hy); t = max(t, aa(-ck * .01)); }
            c = mix(c, dark, t * a.x);
        }
        // colored points (siamese): face, ears, legs, tail
        if (b.y > 0.) { float f = el(r, vec3(0, eyeC.y - .012, nose.z - .012), vec3(.056, .050, .062)), l = (r.y - .075) * 8., tl = (r.z + .20) * 8., e = (.338 - r.y) * 12.; float k = 1. - smoothstep(-.25, .35, min(min(f, l), min(isTail > .5 ? tl : 9., e))); c = mix(c, dark, k * b.y); }
        // white: muzzle, chest, belly, socks, tail tip
        float w = 9.; if (a.y > 0.) { w = min(w, el(r, vec3(0, nose.y - .014, nose.z - .026), vec3(.036, .024, .034) * a.y) * .03); if (a.y > 1.2) w = min(w, max(max(ax + .001 - .17 * max(0., eyeC.y + .034 - r.y), nose.y - .004 - r.y), .262 - r.z)); }
        if (a.w > 0.) { w = min(w, el(r + wob * .5, vec3(0, .175, .215), vec3(.046, .062, .060) * a.w) * .04); w = min(w, el(r + wob * .5, vec3(0, .115, .015), vec3(.050, .036, .110) * a.w) * .04); } if (a.z > 0.) w = min(w, r.y + wob * .6 - a.z); if (b.x > 0. && isTail > .5) w = min(w, r.z + .492 - b.x + wob); c = mix(c, white, aa(w));
        // wood under the paint
        float g = grain(vec3(r.x * 62., r.y * 62., r.z * 7.), px * .8).x; c *= mix(1., g, .55);
        // nose, mouth, inside of the ears, pads
        if (head > .5) { float nn = max(el(r, nose + vec3(0, .0005, -.002), vec3(.0088, .0056, .012)), (nose.y - .0035 - r.y) * 300. + ax * 120.); c = mix(c, mix(vec3(.022, .012, .13), vec3(.90, .10, .55), CO(9).w), aa(nn * .01)); if (nn < 0.) coat = 1.; }
        if (K == 4u) { c = vec3(.95, .46, .85); coat = .2; }
        if (K == 0u && head > .5 && r.y > .322) { vec3 e = vec3(.047, .345, .262); float inn = max(-RN.z + .25, el(vec3(ax, r.y, r.z), e, vec3(.017, .026, .02))); c = mix(c, vec3(.95, .42, .82), aa(inn * .01) * .85); }
    } else if (K == 1u || K == 2u) {   // eyes: painted iris, a pupil that opens and closes, a lid that comes down over it
        vec3 ec = eyeC; if (K == 2u) ec.x = -ec.x; vec3 er = CO(10).xyz, e = (r - ec) / er; if (K == 2u) e.x = -e.x; float rad = length(e.xy), pu = CO(6).z, lid = CO(6).x; vec3 iris = CO(3).rgb; c = mix(iris * 1.25, iris * .55, smoothstep(.15, .78, rad)); c *= .86 + .28 * vn(vec3(atan(e.y, e.x) * 7., rad * 3., 1.)); c = mix(c, vec3(.018, .010, .12), smoothstep(.70, .80, rad));
        vec2 pq = e.xy / vec2(mix(.10, .60, pu), .60); c = mix(c, vec3(.012, .007, .07), aa((length(pq) - 1.) * .1)); c = mix(c, vec3(1.6), aa((length(e.xy - vec2(-.20 * (K == 2u ? -1. : 1.), .30)) - .15) * .1)); c = mix(c, vec3(.75), aa((length(e.xy - vec2(.22 * (K == 2u ? -1. : 1.), -.26)) - .07) * .1)); coat = 1.6; rough = .2;
        float ly = mix(1.05, -.62, lid) + .10 * e.x * e.x; vec3 lc = mix(base, dark, .18); if (b.y > 0.) lc = dark; if (e.y > ly) { c = lc; coat = .5; } else if (e.y > ly - .13 && lid > .02) { c = vec3(.03, .015, .18); }
        float lo = -1.05 + .50 * lid * .6; if (e.y < lo) { c = lc; coat = .5; }
    }
    else if (K == 5u) { c = CO(11).rgb; coat = .9; }
    else if (K == 6u) { c = vec3(1., .92, 1.); coat = .2; }
    // inside the mouth: pink at the lips, dark towards the throat; tongue; teeth
    else if (K == 8u) { float d = clamp((nose.z - .012 - r.z) / .040, 0., 1.); c = mix(vec3(.80, .13, .50), vec3(.055, .012, .17), smoothstep(.0, .75, d)); ao *= mix(.75, .22, d) * smoothstep(-.02, .16, CO(6).y); coat = .5; rough = .3; }
    else if (K == 9u) { c = vec3(1., .30, .66) * (.80 + .25 * smoothstep(.0, .003, ax)); ao *= .8 * smoothstep(-.02, .16, CO(6).y); coat = 1.1; rough = .25; }
    else if (K == 10u) { c = vec3(1., .95, 1.); coat = 1.1; rough = .2; }
    // toe beans: soft pillows, deeper pink where they sink into the fur, a shine on top
    else if (K == 11u) { float d = clamp(-RN.y, 0., 1.); c = mix(vec3(.62, .07, .42), vec3(1., .30, .74), smoothstep(-.05, .65, d)); ao *= mix(.62, 1., smoothstep(0., .6, d)); coat = .9; rough = .30; }
    else { c = vec3(.78, .93, .20); coat = 1.6; rough = .22; }
    o = vec4(haze(shade(P, N, c, rough, coat, ao), P), 1);
}
