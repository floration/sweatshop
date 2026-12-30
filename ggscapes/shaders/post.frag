#version 450
#extension GL_GOOGLE_include_directive : enable
layout(set=0,binding=0) uniform sampler2D scene; // its alpha: 1 / how far away it is, while there is ink to draw
layout(push_constant) uniform P {
    vec4 a;      // where the picture starts, its size
    vec4 b;      // scene pixels per picture pixel, 1 = hangtown's look, how high the picture is, 1 = there is a style
    vec4 ink;    // color, how wide
    vec4 look;   // painted over, which colors, dither, steps
    vec4 dots;   // size of a dot, printed as, how strong, grain
    vec4 tone;   // dark corners, saturation, contrast, glow
    vec4 more;   // time, how wide the picture is
    vec4 curve;  // which one, exposure, how much brighter than white bright things are, contrast
} p;
layout(location=0) flat in float gray;
layout(location=0) out vec4 o;
#include "curves.glsl"
const float B[16] = float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
const uint PAL[182] = uint[](
    0x141210,0xe8f0e4,
    0x0f2a1c,0x305c3c,0x88a840,0xd8e8a0,
    0x85daeb,0x5fc9e7,0x5fa1e7,0x5f6ee7,0x4c60aa,0x444774,0x32313b,0x463c5e,0x5d4776,0x855395,0xab58a8,0xca60ae,0xf3a787,0xf5daa7,0x8dd894,0x5dc190,0x4ab9a3,0x4593a5,0x5efdf7,0xff5dcc,0xfdfe89,0xffffff,
    0xffffcc,0xcccc99,0x999966,0x666633,0x333300,0x666600,0x999933,0xcccc66,0xffff99,0xffff66,0xcccc33,0x999900,0xccff99,0x99cc66,0x669933,0x336600,0x003300,0x336633,0x669966,0x99cc99,0xccffcc,0xccffff,0x99cccc,0x669999,
    0x336666,0x003333,0x000033,0x333366,0x666699,0x9999cc,0xffccff,0xcc99cc,0x996699,0x663366,0x330033,0x660033,0x990033,0xcc3333,0xff6633,0xff9966,0xffcccc,0xcc9999,0x996666,0x663333,0x996600,0xcc9933,0xffcc66,0xffcc99,
    0xcc9966,0x996633,0x663300,0xcc9900,0xffcc00,0xff9900,0xcc6600,0x993300,0x660000,0x330000,0x000000,0x333333,0x666666,0x999999,0xcccccc,0xffffff,
    0x000000,0x0000aa,0x00aa00,0x00aaaa,0xaa0000,0xaa00aa,0xaa5500,0xaaaaaa,0x555555,0x5555ff,0x55ff55,0x55ffff,0xff5555,0xff55ff,0xffff55,0xffffff,
    0x2b2223,0x5b2c2d,0x8c3638,0xc77158,0xd1a36d,0xdcd483,0xcb9551,0x986131,0x6f4b2b,0x453624,0x7e652a,0xac9846,0x68a53c,0x497d2d,0x2b561d,0x164619,0x4e8f55,0x95c39e,0x337569,0x205856,
    0x0d3c42,0x38657e,0x659bb1,0x314780,0x26335e,0x1a1f3d,0x3a2a53,0x5b3568,0x9e6192,0x61234a,0xedf5f4,0xabb0be,0x5b6073,0x303842,0x010b12,0x382a21,0x7c573c,0xa8996b,0x614c4f,0xaf9280,
    0x0c2a5c,0x1c4a8c,0x5a8ac0,0xf4f8ff,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
const int FROM[8] = int[](0, 0, 2, 6, 28, 92, 108, 148), MANY[8] = int[](0, 2, 4, 22, 64, 16, 40, 4);
const float WIDE[8] = float[](0.0, 0.9, 0.34, 0.26, 0.22, 0.42, 0.14, 0.34); // how far apart the colors lie: how strong the dither has to be
const uint GLYPH[12] = uint[](0u, 0x0000004u, 0x0020080u, 0x0007C00u, 0x0471100u, 0x0E8C62Eu, 0x15F2BEAu, 0x1F08C3Fu, 0x0E9D72Eu, 0x1FAD6BFu, 0x1F5FEBFu, 0x1FFFFFFu); // 5 x 5, from nothing to full

float hash(vec2 q) { uvec2 i = uvec2(ivec2(q)); uint h = i.x*0x27d4eb2du ^ i.y*0x165667b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return float(h>>8)/16777216.0; }
vec4 raw(vec2 f) { // a pixel of the picture. Its alpha is that of one point: means of distances draw lines of their own
    ivec2 mx = ivec2(p.a.zw) - 1;
    if (p.b.x > 1.5) {
        ivec2 q = clamp(ivec2(f)*2, ivec2(0), mx);
        vec3 c = vec3(0);
        for (int i = 0; i < 4; i++) c += clamp(texelFetch(scene, min(q + ivec2(i&1, i>>1), mx), 0).rgb, 0.0, 1.0)*0.25;
        return vec4(c, texelFetch(scene, q, 0).a);
    }
    return texelFetch(scene, clamp(ivec2(f*p.b.x), ivec2(0), mx), 0);
}
vec3 one(vec2 f) { return clamp(texelFetch(scene, clamp(ivec2(f*p.b.x), ivec2(0), ivec2(p.a.zw) - 1), 0).rgb, 0.0, 1.0); }
float far_(vec2 f) { return texelFetch(scene, clamp(ivec2(f*p.b.x), ivec2(0), ivec2(p.a.zw) - 1), 0).a; }
float lumOf(vec3 c) { return dot(c, vec3(0.30,0.59,0.11)); }

vec3 painted(vec2 f, float r) { // of four corners around it, the one that is most of one color
    vec3 best = vec3(0);
    float least = 1e9, st = max(1.0, r/4.0);
    int n = int(min(r, 4.0) + 0.5);
    for (int k = 0; k < 4; k++) {
        vec2 s = vec2((k&1)*2 - 1, (k>>1)*2 - 1)*st;
        vec3 m = vec3(0), q = vec3(0);
        for (int j = 0; j <= n; j++)
            for (int i = 0; i <= n; i++) {
                vec3 c = one(f + vec2(i,j)*s);
                m += c;
                q += c*c;
            }
        float w = 1.0/float((n+1)*(n+1));
        m *= w;
        float e = dot(abs(q*w - m*m), vec3(1));
        if (e < least) least = e, best = m;
    }
    return best;
}
vec3 look(vec2 f, float unit) {
    float r = p.look.x*unit;
    vec3 c = r >= 0.75 ? painted(f, r) : raw(f).rgb;
    if (p.tone.w > 0.0) {              // what is bright spills over
        vec3 s = vec3(0);
        for (int i = 0; i < 20; i++) {
            float a = float(i)*2.39996, d = (2.0 + 1.35*float(i))*unit;
            s += max(one(f + vec2(cos(a), sin(a))*d) - 0.66, 0.0)*(1.0 - float(i)/26.0);
        }
        s *= 0.085*p.tone.w;
        c += s*(1.0 - 0.7*clamp(c, 0.0, 1.0)); // less where it is bright already
    }
    if (p.ink.w > 0.0) {
        float w = max(p.ink.w*unit*0.5, 1.0/p.b.x), m = far_(f), a = far_(f + vec2(w,0)), b = far_(f - vec2(w,0)), d = far_(f + vec2(0,w)), e = far_(f - vec2(0,w));
        float t = (abs(a + b - 2.0*m) + abs(d + e - 2.0*m))/max(max(m, max(a,b)), max(max(d,e), 1e-5));
        float line = smoothstep(0.07, 0.16, t)*smoothstep(0.0009, 0.0035, max(m, max(max(a,b), max(d,e)))); // far off there would be nothing but lines
        float l0 = lumOf(one(f + vec2(w,w))) - lumOf(one(f - vec2(w,w))), l1 = lumOf(one(f + vec2(w,-w))) - lumOf(one(f + vec2(-w,w)));
        line = max(line, smoothstep(0.22, 0.42, abs(l0) + abs(l1))*0.45*smoothstep(0.004, 0.012, m));
        c = mix(c, p.ink.rgb, clamp(line*min(p.ink.w, 1.0), 0.0, 1.0));
    }
    c = mix(vec3(lumOf(c)), c, p.tone.y);
    return max((c - 0.45)*p.tone.z + 0.45, vec3(0));
}
vec3 only(vec3 c, int k) { // the closest of a few colors
    vec3 best = vec3(0);
    float least = 1e9;
    for (int i = 0; i < MANY[k]; i++) {
        uint q = PAL[FROM[k] + i];
        vec3 t = vec3(q>>16 & 255u, q>>8 & 255u, q & 255u)/255.0, d = (c - t)*vec3(0.85, 1.15, 0.75);
        float e = dot(d,d) + 0.6*pow(lumOf(c) - lumOf(t), 2.0);
        if (e < least) least = e, best = t;
    }
    return best;
}
vec3 developed(vec3 c) { // the scene is worked out in display values: back to light, brighter than white where it was close to it, and through the curve
    c = max(c, vec3(0));
    float m = mix(max(c.r, max(c.g, c.b)), lumOf(c), 0.6), t = smoothstep(0.74, 1.20, m);
    vec3 l = pow(c, vec3(2.2))*(1.0 + p.curve.z*t*t)*p.curve.y;
    l = 0.18*pow(l/0.18, vec3(p.curve.w));
    return pow(curve(l*gray, int(p.curve.x + 0.5)), vec3(1.0/2.2));
}
vec3 filmed(vec2 f) { // each point by itself, or the edge of something very bright would be jagged
    ivec2 mx = ivec2(p.a.zw) - 1;
    if (p.b.x < 1.5) return developed(texelFetch(scene, clamp(ivec2(f*p.b.x), ivec2(0), mx), 0).rgb);
    ivec2 q = clamp(ivec2(f)*2, ivec2(0), mx);
    vec3 c = vec3(0);
    for (int i = 0; i < 4; i++) c += developed(texelFetch(scene, min(q + ivec2(i&1, i>>1), mx), 0).rgb)*0.25;
    return c;
}
void main() {
    vec2 f = gl_FragCoord.xy - p.a.xy;
    if (p.b.w < 0.5) {
        bool film = p.curve.x > 0.5;
        vec3 c = film ? filmed(f) : raw(f).rgb;
        if (p.tone.w > 0.0) {          // a sky can make bright things glow, without any style
            float unit = p.b.z/720.0;
            vec3 s = vec3(0);
            for (int i = 0; i < 36; i++) {
                float a = float(i)*2.39996, d = (1.5 + 0.075*float(i)*float(i))*unit*0.62;
                vec3 q = one(f + vec2(cos(a), sin(a))*d);
                s += q*smoothstep(0.80, 1.05, max(q.r, max(q.g, q.b)))*(1.0 - float(i)/40.0);
            }
            s *= 0.036*p.tone.w;
            c += s*(1.0 - 0.75*clamp(c, 0.0, 1.0));
        }
        if (!film) c = c*(1.0 + 0.10*c);
        else c += (hash(gl_FragCoord.xy) - 0.5)/255.0; // no steps in a clear sky
        if (p.b.y > 0.5) {
            ivec2 px = ivec2(f*p.b.x);
            float bay = (B[(px.y&3)*4 + (px.x&3)] + 0.5)/16.0 - 0.5;
            c = floor(clamp(c,0.0,1.0)*40.0 + 0.5 + bay*0.9)/40.0;
        }
        o = vec4(c, 1);
        return;
    }
    float unit = p.b.z/720.0, dot_ = max(1.0, floor(p.dots.x*unit + 0.5)); // sizes are meant for a picture 720 high
    int print = int(p.dots.y + 0.5), pal = int(p.look.y + 0.5);
    float A = p.dots.z;
    vec2 cell = floor(f/dot_), at = (cell + 0.5)*dot_;
    float big = max(5.0, floor(10.0*unit + 0.5));
    if (print == 4) cell = floor(f/big), at = (cell + 0.5)*big;
    vec3 c = look(at, unit);
    c = c*(1.0 + 0.10*c);
    ivec2 b = ivec2(cell);
    float bay = (B[(b.y&3)*4 + (b.x&3)] + 0.5)/16.0 - 0.5;
    if (p.dots.w > 0.0) c += (hash(cell + floor(p.more.x*12.0)*vec2(17.0,31.0)) - 0.5)*0.22*p.dots.w;
    vec2 e = f/vec2(p.more.y, p.b.z) - 0.5;
    c *= 1.0 - p.tone.x*smoothstep(0.25, 0.80, length(e*vec2(1.15,1.0)));
    if (print == 2) {                  // hatching, closer where it is darker
        float l = lumOf(c), w = 5.0*unit, h = 0.0;
        for (int i = 0; i < 3; i++) {
            float a = 0.85 + float(i)*0.75, k = abs(fract(dot(f, vec2(cos(a), sin(a)))/w + 0.13*sin(dot(f, vec2(-sin(a), cos(a)))/(w*9.0))) - 0.5)*2.0;
            h = max(h, smoothstep(0.62, 0.85, k)*smoothstep(0.42 - 0.13*float(i), 0.24 - 0.11*float(i), l));
        }
        c *= 1.0 - 0.75*A*h;
    }
    if (pal > 0) c = only(clamp(c + bay*p.look.z*WIDE[pal], 0.0, 1.0), pal);
    else if (p.look.w > 0.5) c = floor(clamp(c,0.0,1.0)*p.look.w + 0.5 + bay*p.look.z)/p.look.w;
    if (print == 1) {                  // three plates of dots, each turned its own way, over black
        float w = max(3.0, 5.0*unit);
        vec3 q;
        for (int i = 0; i < 3; i++) {
            float a = i == 0 ? 0.26 : i == 1 ? 1.31 : 0.0;
            vec2 g = vec2(cos(a)*f.x + sin(a)*f.y, cos(a)*f.y - sin(a)*f.x)/w, k = fract(g) - 0.5;
            float want = sqrt(clamp(1.0 - c[i], 0.0, 1.0))*0.74;
            q[i] = smoothstep(want - 0.16, want + 0.16, length(k));
        }
        c = mix(c, mix(c, q, 0.55), A);
    } else if (print == 3) {           // a tube: lines, and three colors side by side
        float y = f.y/max(2.0, 3.0*unit);
        c *= 1.0 - A*0.42*smoothstep(0.2, 0.5, abs(fract(y) - 0.5));
        int i = int(mod(f.x/max(1.0, unit), 3.0));
        c *= mix(vec3(1), vec3(i==0,i==1,i==2)*0.45 + 0.85, A*0.6);
        c *= 1.0 + 0.04*A*sin(p.more.x*2.0 + f.y/p.b.z*9.0);
    } else if (print == 4) {           // a letter for how bright it is
        float l = clamp(lumOf(c), 0.0, 1.0);
        int k = int(clamp(pow(l, 0.68)*10.5 + bay*0.9, 0.0, 10.0));
        ivec2 g = ivec2((f/big - cell)*6.0);
        float on = g.x < 5 && g.y < 5 ? float(GLYPH[k] >> uint(g.y*5 + g.x) & 1u) : 0.0;
        vec3 ch = c/max(max(c.r, max(c.g, c.b)), 0.08)*(0.45 + 0.75*sqrt(l));
        c = mix(c, vec3(0.03,0.035,0.05) + ch*on, A);
    } else if (print == 5) {           // threads over and under each other
        vec2 g = f/max(2.0, 3.0*unit);
        float up = mod(floor(g.x) + floor(g.y), 2.0), t = up > 0.5 ? fract(g.x) : fract(g.y);
        c *= 1.0 + A*(0.16*sin(t*3.14159) - 0.10 + (hash(floor(g)) - 0.5)*0.07);
    }
    o = vec4(clamp(c, 0.0, 1.0), 1);
}
