#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 iN;
layout(location = 2) in vec4 C;
layout(location = 3) in vec3 M; // flash, cloaked, edge or for sculpted models which texture
layout(location = 5) in vec2 U;
layout(set = 0, binding = 9) uniform sampler2DArray paints; // the sculpted models' own: color, the owner's part
layout(set = 0, binding = 10) uniform sampler2DArray forms; // normal x and y, roughness, metal
layout(location = 4) in vec3 L; // the place on the model itself, where its texture is laid on
layout(location = 0) out vec4 o;
layout(set = 0, binding = 8) uniform sampler2DArray skins; // see skins.h: slope, lightness, wear
// plain, armor, hull, cloth, camo, rubber, steel, concrete, sheet, tread plate, stripes, gun, burlap, bark, rock, machinery
const float TILE[16] = float[16](1.2, .5, 2.6, .30, 1.1, .36, .5, 4., 2.4, .9, 1.1, .20, .5, 1.5, 6., 2.4); // meters a picture covers
const float ROUGH[16] = float[16](.7, .48, .50, .95, .95, .80, .34, .92, .62, .46, .55, .50, 1., 1., .92, .52);
const float METAL[16] = float[16](0., .10, .10, 0., 0., 0., .95, 0., .25, .75, 0., .35, 0., 0., 0., .4);
const float WEARS[16] = float[16](.0, .8, .8, 0., 0., 0., 0., 0., .8, .6, 0., .8, 0., 0., 0., .4);
void main() {
    vec3 n = normalize(iN), v = normalize(g.cam.xyz - P), px = dFdx(P), py = dFdy(P), ng = cross(px, py);
    if (dot(ng, v) < 0.) ng = -ng;
    int mat = int(C.w * 127. + .5);
    if (mat != 100 && dot(n, ng) < 0.) n = -n;
    if (M.y > .5) { // cloaked: a shimmer that lets most of the picture through
        ivec2 q = ivec2(gl_FragCoord.xy);
        float f = pow(1. - abs(dot(n, v)), 2.);
        if (((q.x + q.y * 2) & 3) != 0 && f < .55) discard;
        o = vec4(haze(skyBase(reflect(-v, n)) * (.55 + .5 * f), P), 1);
        return;
    }
    vec3 c = C.rgb, r;
    if (mat > 100) {
        r = c * 2.3;
    } else {
        float rough = .06, metal = 0., wear = 0., lamp = 0.;
        if (mat == 100) {
            float k = floor(M.z + .5);
            vec2 dx = dFdx(U), dy = dFdy(U);
            vec4 t = textureGrad(paints, vec3(U, k), dx, dy), s = textureGrad(forms, vec3(U, k), dx, dy);
            c = t.rgb * mix(vec3(1), C.rgb / .16, t.a), rough = s.z, metal = s.w;
            // the same sum as in tools/kit.py, turned round
            float side = dot(n, cross(px, py)) < 0. ? -1. : 1.;
            vec3 ta = cross(py, n) * side, tb = cross(n, px) * side, T = ta * dx.x + tb * dy.x, B = ta * dx.y + tb * dy.y;
            float q = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-20));
            vec2 b = s.xy * 2. - 1.;
            if (dot(b, b) < .0004) b = vec2(0);
            vec3 m = n * sqrt(max(1. - dot(b, b), .02)) + (T * b.x + B * b.y) * q;
            // threads and grain are finer than the texture
            vec3 lx = dFdx(L), ly = dFdy(L), a = abs(cross(lx, ly));
            int w = a.x > a.y && a.x > a.z ? 0 : a.y > a.z ? 1 : 2;
            vec2 g2 = w == 0 ? L.zy : w == 1 ? L.xz : L.xy, gx = w == 0 ? lx.zy : w == 1 ? lx.xz : lx.xy, gy = w == 0 ? ly.zy : w == 1 ? ly.xz : ly.xy;
            bool cloth = rough > .86;
            float f = cloth ? 5. : 9.;
            if (rough > .12) {
                vec4 d = textureGrad(skins, vec3(g2 * f, cloth ? 3. : 0.), gx * f, gy * f);
                vec2 e = (d.xy * 2. - 1.) * (cloth ? .55 : .22);
                vec3 Tg = ta * gx.x + tb * gy.x, Bg = ta * gx.y + tb * gy.y;
                m += (Tg * e.x + Bg * e.y) * inversesqrt(max(max(dot(Tg, Tg), dot(Bg, Bg)), 1e-20));
                c *= mix(1., d.z * 2., cloth ? .7 : .3);
            }
            n = normalize(m);
            if (dot(n, v) < .02) n = normalize(n + v * (.02 - dot(n, v)));
            if (!studio()) {
                float d = .20 * smoothstep(.55, .98, n.y) * (.4 + .9 * noise(L * 2.3 + 3.));
                c = mix(c, vec3(.36, .30, .23), d), rough = mix(rough, .95, d), metal *= 1. - d;
            }
            if (rough < .12) mat = 80, c *= .7;
        } else if (mat < 16) {
            vec3 lx = dFdx(L), ly = dFdy(L), a = abs(cross(lx, ly)); // laid on from the side the surface faces most
            int k = a.x > a.y && a.x > a.z ? 0 : a.y > a.z ? 1 : 2;
            float s = 1. / TILE[mat];
            vec2 uv, dx, dy;
            if (k == 0) uv = L.zy, dx = lx.zy, dy = ly.zy;
            else if (k == 1) uv = L.xz, dx = lx.xz, dy = ly.xz;
            else uv = L.xy, dx = lx.xy, dy = ly.xy;
            dx *= s, dy *= s;
            vec4 t = textureGrad(skins, vec3(uv * s + float(k) * .37, mat), dx, dy);
            vec2 b = t.xy * 2. - 1.;
            if (mat == 4) b += (textureGrad(skins, vec3(uv * 4., 3), dx * 4. / s, dy * 4. / s).xy * 2. - 1.) * .45;
            vec3 ta = cross(py, n), tb = cross(n, px), T = ta * dx.x + tb * dy.x, B = ta * dx.y + tb * dy.y;
            float q = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-20));
            n = normalize(n + (T * b.x + B * b.y) * q * 1.15);
            c *= t.z * 2.;
            rough = ROUGH[mat], metal = METAL[mat], wear = t.w * WEARS[mat];
            if (mat == 4) c *= .38 + 1.2 * t.w; // four tones of camouflage
            else if (mat == 10) c = mix(vec3(.025), c, t.w);
            else if (mat == 15) lamp = smoothstep(.75, .95, t.w), wear = 0.;
            float near_ = 1. - smoothstep(10., 60., length(P - g.cam.xyz)), dirt = noise(L * 1.7 + 3.);
            if (M.z > .5 && WEARS[mat] > 0.) wear = max(wear, smoothstep(.42, .62, noise(L * 34.) * .55 + noise(L * 7.) * .45) * .75 * near_);
            c = mix(c, vec3(.33, .32, .31), wear), metal = mix(metal, .9, wear), rough = mix(rough, .38, wear);
            c *= .80 + .38 * dirt;
            if (!studio()) { // dust settles on what lies flat
                float d = .34 * smoothstep(.45, .95, n.y) * (.4 + .9 * dirt) + .07;
                c = mix(c, vec3(.36, .30, .23), d), rough = mix(rough, .95, d), metal *= 1. - d;
            }
        }
        float sk, nv = max(dot(n, v), 0.);
        vec3 l = lightAt(P, n, .9, sk), rf = reflect(-v, n), h = normalize(g.sun.xyz + v);
        vec3 sharp = rf.y > 0. ? skyBase(rf) : mix(skyBase(vec3(rf.x, .02, rf.z)), vec3(.24, .20, .16), smoothstep(0., .35, -rf.y));
        if (studio()) sharp = mix(vec3(.12), vec3(.75), smoothstep(-.3, .8, rf.y));
        vec3 soft = mix(vec3(.24, .20, .17), vec3(.42, .52, .60), .5 + .5 * rf.y), env = mix(sharp, soft, smoothstep(.1, .75, rough));
        float a2 = rough * rough;
        a2 *= a2;
        float nh = max(dot(n, h), 0.), d = nh * nh * (a2 - 1.) + 1., gl = min(a2 / (3.14 * d * d) * .25, 9.) * max(dot(n, g.sun.xyz), 0.) * sk;
        if (mat == 80) {
            float fr = pow(1. - nv, 4.);
            r = c * l * .35 + env * (.22 + .9 * fr) + g.sunCol.rgb * pow(nh, 260.) * 5. * sk;
        } else {
            vec3 F0 = mix(vec3(.04), c, metal), F = F0 + (1. - F0) * pow(1. - nv, 5.) * (1. - rough) * .8;
            r = c * (1. - metal * .85) * l + env * F + g.sunCol.rgb * F0 * gl * 3.;
            r += lamp * vec3(1.6, 1.1, .5);
        }
    }
    r = mix(r, vec3(2.2, 2.0, 1.8), M.x * .5);
    o = vec4(haze(r, P), 1);
}
