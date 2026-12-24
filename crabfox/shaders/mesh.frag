#version 450
#extension GL_GOOGLE_include_directive : enable
#define USE_SKYTEX
#include "common.glsl"
// The colour work happens per vertex in mesh.vert; here only the "textures" (matcap, sea patterns) are applied.
layout(location=0) in vec3 rel; layout(location=1) in vec3 light; layout(location=2) in vec3 wp; layout(location=3) in vec4 c; layout(location=4) flat in int mat;
layout(location=5) flat in float diss; layout(location=6) in vec3 add; layout(location=7) in vec4 fog; layout(location=8) in vec2 mc;
layout(location=0) out vec4 o;
layout(set=0, binding=1) uniform sampler2DArray matcap;   // layer 0 the crab, layer 1 the enemy bullets. Nearest sampling:
                                                         // the N64 3-point filter below does the blending
vec3 n64Filter(vec2 uv, float layer) {   // three texels blended on whichever triangle of the texel square the sample falls in
    vec2 sz = vec2(textureSize(matcap, 0).xy);
    vec2 pa = vec2(1.0 / sz.x, 0.0), pb = vec2(0.0, 1.0 / sz.y);
    vec2 uvc = uv - 0.5 / sz;
    vec3 d = texture(matcap, vec3(uvc, layer)).rgb, a = texture(matcap, vec3(uvc + pa, layer)).rgb;
    vec3 b = texture(matcap, vec3(uvc + pb, layer)).rgb, cc = texture(matcap, vec3(uvc + pa + pb, layer)).rgb;
    vec2 f = fract(uvc * sz); float k = step(1.0, f.x + f.y);
    vec3 lo = d + f.x * (a - d) + f.y * (b - d);
    vec3 hi = cc + (1.0 - f.x) * (b - cc) + (1.0 - f.y) * (a - cc);
    return mix(lo, hi, k);
}

vec3 ocean(vec3 dir, float d) {
    float t = v.cam.w;
    vec2 q = vec2(wp.x, wp.z - v.misc.x);   // track coordinates: the pattern rushes at you as the world scrolls
    float w1 = sin(q.y*0.28 + sin(q.x*0.045)*2.2 + t*1.4);
    float w2 = sin(q.x*0.19 + q.y*0.11 - t*1.1);
    float w3 = sin(q.y*0.9 + q.x*0.35 + t*2.6);
    vec3 n = normalize(vec3(w2*0.05 + w3*0.03, 1.0, w1*0.09 + w3*0.04));
    vec3 col = mix(vec3(0.015, 0.05, 0.13), vec3(0.05, 0.20, 0.32), 0.5 + 0.3*w1);
    // goochie: no neon grid on a real sea (that's only the loading box between levels). Instead: whitecaps streaking
    // on the wave crests, and a glittering path of warm light on the water under the low sunset glow
    float fade = exp(-d*0.006);
    float crest = smoothstep(0.55, 0.95, w1 * 0.6 + w3 * 0.4) * vnoise(q * vec2(0.22, 0.06) + vec2(0.0, t * 0.3), 41);
    col += vec3(0.85, 0.90, 0.95) * smoothstep(0.35, 0.6, crest) * 0.35 * fade;
    float lane = exp(-abs(wp.x) * 0.035);   // the glitter path runs toward the glow on the horizon
    float sp = vnoise(q * vec2(2.6, 0.9) + vec2(t * 0.8, t * 1.7), 43) * vnoise(q * vec2(1.3, 2.1) - vec2(t * 1.1, 0.0), 44);
    col += vec3(1.0, 0.62, 0.38) * smoothstep(0.5, 0.7, sp) * lane * 0.8 * fade;
    vec3 r = reflect(dir, n); r.y = abs(r.y);
    float fres = 0.12 + 0.88*pow(1.0 - max(dot(-dir, n), 0.0), 5.0);
    col = mix(col, skyCol(r), clamp(fres, 0.0, 0.85));
    return col;
}

vec3 seabed(float d) {   // sand ripples with caustics crawling over them
    vec2 q = vec2(wp.x, wp.z - v.misc.x);
    float rip = sin(q.y*0.45 + sin(q.x*0.07)*2.5) * 0.5 + 0.5;
    vec3 col = mix(vec3(0.22, 0.26, 0.26), vec3(0.42, 0.44, 0.36), rip * (0.6 + 0.4*vnoise(q*0.05, 9)));
    col = mix(col, col * vec3(0.55, 0.65, 1.25), darkAmt());   // navy sand in the canyon
    col += mix(vec3(0.35, 0.80, 0.90), vec3(0.35, 0.50, 1.0), darkAmt()) * caustic(q, v.cam.w) * 0.6 * (1.0 - 0.6 * darkAmt());
    col = mix(col, col * vec3(0.22, 0.26, 0.55) + vec3(0.25, 0.35, 0.9) * caustic(q, v.cam.w) * 0.25, nightAmt());   // night: moonlit indigo sand, faint violet caustics
    return col * (1.0 - 0.5 * darkAmt());
}
vec3 surface(vec3 dir, float d) {   // the underside of the waves: bright, rippling
    vec2 q = vec2(wp.x, wp.z - v.misc.x);
    float c = caustic(q * 0.7, v.cam.w * 1.3);
    float w = sin(q.x*0.21 + v.cam.w*1.2) * sin(q.y*0.17 - v.cam.w*0.9);
    vec3 s = vec3(0.30, 0.72, 0.85) * (0.75 + 0.25*w) + vec3(0.7, 0.95, 1.0) * c * 0.6;
    s = mix(s, vec3(0.08, 0.10, 0.34) * (0.8 + 0.2*w) + vec3(0.45, 0.5, 1.0) * c * 0.35, nightAmt());   // night: the waves' underside deep blue, a pale shimmer
    return s * (1.0 - 0.55 * darkAmt());
}

void main() {
    if (diss > 0.0) {   // screen-door dissolve on the 4x4 ordered pattern
        const float M[16] = float[16](0.,8.,2.,10.,12.,4.,14.,6.,3.,11.,1.,9.,15.,7.,13.,5.);
        ivec2 q = ivec2(gl_FragCoord.xy) & 3; if (diss > (M[q.y*4 + q.x] + 0.5) / 16.0) discard;
    }
    float d = length(rel); vec3 dir = rel / max(d, 1e-4);
    bool edge = false;
    if (diss < 0.0 && v.mask.w > 0.0) {   // a cloud: cut a bubbly round hole where it's in front of the crab
        vec3 C = v.mask.xyz; float along = dot(C, dir);
        if (d < along) {
            // the whole shape boils (goochie): it's redrawn only 8 times a second, like hand-drawn animation, and every
            // redraw it's a fresh bubbly outline (lobes re-rolled, the centre nudged), never a smooth morph
            int bf = int(floor(v.cam.w * 8.0)); float t = float(bf) / 8.0;
            float h1 = hash(ivec3(bf, 17, 3)) * 6.2832, h2 = hash(ivec3(bf, 29, 5)) * 6.2832, h3 = hash(ivec3(bf, 41, 7)) * 6.2832;
            // (goochie: the whole shape boils, not just the line) - every redraw the hole jumps: a bit bigger or smaller,
            // shoved off centre, its bubbles turned round and re-sized, so the cut itself visibly redraws
            vec3 jit = vec3(hash(ivec3(bf, 53, 1)) - 0.5, hash(ivec3(bf, 61, 2)) - 0.5, 0.0) * v.mask.w * 0.16;
            vec3 p = C + jit - dir * along; float ang = atan(p.y, p.x);
            float sc = 1.0 + (hash(ivec3(bf, 71, 9)) - 0.5) * 0.14;
            float R = v.mask.w * sc * (1.0 + (0.08 + 0.06 * hash(ivec3(bf, 83, 4))) * abs(sin(ang * 4.0 + h1 * 0.25 + t * 0.9)) + 0.05 * sin(ang * 7.0 - t * 2.3 + h2 * 0.3) + 0.03 * sin(ang * 11.0 + t * 3.1));
            R += v.mask.w * (0.07 * sin(ang * 5.0 + h1) + 0.05 * sin(ang * 9.0 + h2));
            float lw = v.mask.w * (0.075 + 0.015 * sin(ang * 9.0 + h3));
            float pr = length(p);
            if (pr < R) discard;
            edge = pr < R + lw;
        }
    }
    vec3 col; float u = uwAmt();
    if (mat == 2 || mat == 7) {   // (each called in one place only: they're big, and every call is another copy to compile)
        col = vec3(0.0); if (u < 0.999) col = ocean(dir, d);
        if (u > 0.001) col = mix(col, seabed(d), u >= 0.999 ? 1.0 : u);
        if (mat == 7) col = mix(col, c.rgb * light + add, clamp(mc.x, 0.0, 1.0));   // the canyon: the same sand as the floor, thinning out into lit rock up the slope
    }
    else if (mat == 5) col = surface(dir, d);
    else if (mat == 3 || mat == 4) col = n64Filter(mc, float(mat - 3)) * c.rgb + c.rgb * light + add;
    else if (mat == 6) col = n64Filter(mc, 2.0) * c.rgb * (0.85 + 0.3 * light) + add;   // gold: mostly the matcap, a touch of scene light
    else col = c.rgb * light + add;
    if (edge) col = vec3(1.25);   // the hole's rim: a wobbly bright white line (goochie)
    float fa = mat == 5 ? fog.a * (1.0 - 0.5 * darkAmt()) : fog.a;   // the canyon's surface sits high up: let it show through the murk
    o = vec4(mix(col, fog.rgb, fa), 1.0);   // per-vertex fog
}
