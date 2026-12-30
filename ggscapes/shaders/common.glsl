// Shared by every scene shader. The look (air, clouds, daylight) is hangtown's, with the sun, the clouds and the way up set free.
layout(set=0,binding=0) uniform View {
    mat4 vp;              // camera-relative
    vec4 cam;             // xyz eye, w time
    vec4 right, up, fwd;  // w: tan half fov x, y, 1 = draw the sky as an equirect picture, 2 = as it is but with all its brightness
    vec4 env;             // haze distance, street level, cloud level below, +1 hanging / -1 standing
    vec4 pal[10];         // horizon away / toward sun, overhead, below, sun disc, cloud shade / lit, sunlight, bounce, top light. pal[0].w: night
    vec4 sun;             // direction, w: how bright the disc is
    vec4 sky;             // clouds below, clouds above, amount, cloud level above
    vec4 hdr;             // picture on, turned by, exposure, blurriest mip
    vec4 surf;            // shape (-1 flat), side, radius, street level
    vec4 misc;            // wind, size of a pixel at one meter, ledge paint, stars everywhere
    vec4 walk;            // whole tiles walked so far, in meters. w: how far the sun is eclipsed
    vec4 bodies;          // how many more suns and planets, size of the sun squared (1 = hangtown's), its strength, how many of the others give light
    vec4 orb[48];         // six for each: orbs.glsl
    vec4 wx[4];           // weather: weather.glsl
    vec4 cave, cave2, sea, seaCol, seaCut; // deep.glsl
    vec4 slots[7];        // where the 5 x 5 tiles around the eye are kept
    vec4 st[13];          // the style, see src/style.h: how much color, tones, wrap, rim | shine, faces, shiver, surface | how strong, on, ink, how large | shade | rim | 8 colors
    vec4 rock, vein;      // rock.glsl
    vec4 globe, gx, gy, gz, gair, cityM, cityX, cityY; // the Earth, 1 to 1,000: planet.glsl
    vec4 mark[65];        // paintings on the rock: paint.glsl
    vec4 lk;              // src/looks.h: fine detail close by, darker grass roots, light through leaves, soft shores
    vec4 lk2;             // things lie in the water upside down, how dark shadows are, how soft
    vec4 shX, shY, shL, shD, shC[4]; // the sun's four maps: which way they lie, toward the sun, how deep each is; middle and half size of each
} v;
layout(set=0,binding=3) uniform sampler2D skyPic;
#ifndef NO_DEEP
layout(set=0,binding=9) uniform sampler2DShadow sunMap;
#endif
const float PI = 3.14159265;

uint hashu(uvec3 p) { uint h = p.x*0x27d4eb2du ^ p.y*0x165667b1u ^ p.z*0x9e3779b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return h; }
float hash(ivec3 p) { return float(hashu(uvec3(p)) >> 8) / 16777216.0; }
float vnoise(vec2 p, int sd) {
    ivec2 i = ivec2(floor(p));
    vec2 f = p - vec2(i);
    f = f*f*(3.0-2.0*f);
    return mix(mix(hash(ivec3(i,sd)), hash(ivec3(i+ivec2(1,0),sd)), f.x), mix(hash(ivec3(i+ivec2(0,1),sd)), hash(ivec3(i+ivec2(1,1),sd)), f.x), f.y);
}

// A picture is linear light; the scene is worked out in display values. Straight up to 0.8, then it bends so highlights keep some shape.
vec3 developed(vec3 c) {
    c = pow(max(c*v.hdr.z, vec3(0)), vec3(1.0/2.2));
    return mix(c, 0.8 + 0.2*(1.0 - exp(-(c - 0.8)/0.2)), step(vec3(0.8), c));
}
vec3 picture(vec3 d, float lod) {
    float yaw = atan(d.x, -d.z) + v.hdr.y;
    return developed(textureLod(skyPic, vec2(fract(yaw/(2.0*PI) + 0.5), acos(clamp(d.y,-1.0,1.0))/PI), lod).rgb);
}

vec3 air(vec3 d) {        // sky without clouds or sun disc: also the haze color
    if (v.hdr.x > 0.5) return picture(normalize(vec3(d.x, d.y*0.6, d.z)), v.hdr.w);
    float s = max(0.0, dot(d, v.sun.xyz));
    vec3 hor = mix(v.pal[0].rgb, v.pal[1].rgb, pow(s, 2.5));
    vec3 c = d.y > 0.0 ? mix(hor, v.pal[2].rgb, smoothstep(0.0, 0.55, d.y)) : mix(hor, v.pal[3].rgb, smoothstep(0.0, 0.35, -d.y));
    c += v.pal[1].rgb*vec3(1.0,0.75,0.55)*pow(s, 24.0)*0.24;
    if (v.bodies.w > 0.5)
        for (int i = 0; i < int(v.bodies.x + 0.5); i++)
            if (v.orb[i*6+1].w < 0.5 && v.orb[i*6+2].w > 0.0) { // every sun colors the air around it
                float t = max(0.0, dot(d, v.orb[i*6].xyz));
                c += v.orb[i*6+1].rgb*v.orb[i*6+2].w*v.orb[i*6+4].x*(pow(t, 24.0)*0.55 + pow(t, 3.0)*0.35*(1.0 - smoothstep(0.0, 0.6, abs(d.y))))*(1.0 - 0.7*clamp(c, 0.0, 1.0));
            }
    return c;
}
float g_sun = 1.0; // how much of the sun gets here: less under a cloud
#include "orbs.glsl"
#ifndef NO_DEEP
#include "deep.glsl"
#endif
#include "weather.glsl"
#include "space.glsl"

// A sheet of cloud at some level, with parallax. hi: seen from below
vec4 clouds(vec3 d, float level, bool hi) {
    float t = clamp((level - v.cam.y)/d.y, 1.0, 1.0e5);
    vec2 p = v.cam.xz + v.walk.xz + d.xz*t + vec2(3.0,1.7)*v.cam.w*v.misc.x;
    float a = vnoise(p/95.0,1)*0.52 + vnoise(p/41.0,2)*0.26 + vnoise(p/17.0,3)*0.14 + vnoise(p/7.0,4)*0.08*smoothstep(500.0,100.0,t);
    vec2 q = p - v.sun.xz*16.0;
    float b = vnoise(q/95.0,1)*0.52 + vnoise(q/41.0,2)*0.26 + vnoise(q/17.0,3)*0.14, l = clamp(0.5 + (b-a+0.04)*-3.4, 0.0, 1.0);
    vec3 k = mix(v.pal[5].rgb, v.pal[6].rgb, clamp(smoothstep(0.30,0.66,a)*0.62 + l*0.42, 0.0, 1.0));
    float gap = 1.0 - v.sky.z, cover = v.sky.z >= 0.995 ? 1.0 : smoothstep(gap*0.75, gap*0.75 + 0.16, a);
    return vec4(k, cover*exp(-t/(hi ? 900.0 : 520.0)));
}
vec3 pictureSky(vec3 d) {
    if (v.fwd.w > 1.5) return pow(max(textureLod(skyPic, vec2(fract((atan(d.x,-d.z)+v.hdr.y)/(2.0*PI)+0.5), acos(clamp(d.y,-1.0,1.0))/PI), 0.0).rgb*v.hdr.z, vec3(0)), vec3(1.0/2.2)); // for a cubemap: nothing bent, however bright
    return v.fwd.w > 0.5 ? textureLod(skyPic, vec2(fract((atan(d.x,-d.z)+v.hdr.y)/(2.0*PI)+0.5), acos(clamp(d.y,-1.0,1.0))/PI), 0.0).rgb : picture(d, 0.0);
}
vec3 skyCol(vec3 d) {
    float shine = 0.0;
    if (v.hdr.x > 0.5) {
        vec3 p = pictureSky(d);
        if (v.bodies.x < 0.5 && v.wx[1].x + v.wx[2].x + v.wx[2].y + v.wx[3].x + v.wx[3].z + v.wx[3].w <= 0.0) return p;
        bool light = v.fwd.w > 0.5 && v.fwd.w < 1.5;    // then the picture goes out as linear light
        if (light) p = pow(max(p, vec3(0)), vec3(1.0/2.2));
        p = orbsOver(p + cosmos(d), d, true, shine) + aurora(d) + rainbow(d);
        if (v.wx[1].x > 0.0) p = mix(p, fogColor(d), fogAt(d, 6000.0));
        return light ? pow(max(p, vec3(0)), vec3(2.2)) : p;
    }
    vec3 c = air(d);
    float s = dot(d, v.sun.xyz), size = v.bodies.y, disc = 0.0;
    if (size > 0.0) {
        c += v.pal[1].rgb*vec3(1.0,0.8,0.65)*0.18*smoothstep(0.96, 1.0, s);
        if (v.walk.w > 0.0) c += v.pal[4].rgb*v.walk.w*0.9*exp(-max(length(cross(d, v.sun.xyz))/(0.0838*sqrt(size)) - 1.0, 0.0)*1.9)*step(0.0, s); // what is left to see of it in an eclipse
        disc = smoothstep(1.0 - 0.0038*size, 1.0 - 0.0032*size, s);
        c = mix(c, v.pal[4].rgb*v.sun.w, disc);
    }
    float high = v.misc.w > 0.5 ? 1.0 : smoothstep(0.02,0.2,d.y);
    if (v.pal[0].w > 0.3 && high > 0.0) {
        vec3 q = floor(d*210.0);
        float star = step(0.9972, hash(ivec3(q)+700));
        if (star > 0.0 && (v.misc.w > 0.1 || v.wx[3].x + v.wx[3].z + v.wx[3].w > 0.0)) { // out in space they are points of light, no two as bright
            float b = hash(ivec3(q)+811), l = length(d - normalize(q + 0.5))*210.0, w = max(0.10 + 0.22*b*b*b, v.misc.y*160.0);
            star = exp(-l*l/(w*w))*(0.45 + 1.1*b);
        }
        c += vec3(0.8,0.85,1.0)*star*(v.pal[0].w-0.3)*high*(1.0-disc);
    }
    c += cosmos(d)*(1.0 - disc);
    if (v.bodies.x > 0.5) {
        c = orbsOver(c, d, true, shine);
        disc = max(disc, shine);
    }
    c += aurora(d);
    if (v.wx[0].x > 0.5) {
        vec4 k = overcast(d, 1.0e6);
        c = mix(c, k.rgb, k.a*(1.0 - 0.6*disc*(1.0 - v.wx[2].w)*step(2.5, v.wx[0].x)));
    } else {
    if (v.sky.x > 0.5 && d.y < -0.004 && v.cam.y > v.env.z) { vec4 k = clouds(d, v.env.z, false); c = mix(c, k.rgb, k.a); }
    if (v.sky.y > 0.5 && d.y > 0.004 && v.cam.y < v.sky.w) { vec4 k = clouds(d, v.sky.w, true); c = mix(c, k.rgb, k.a*(1.0 - 0.8*disc)); } // the sun shines through thin cloud
    }
    c += rainbow(d);
    if (v.wx[1].x > 0.0) c = mix(c, fogColor(d), fogAt(d, 6000.0));
    return c;
}
float haze(float d) { return 1.0 - exp(-pow(d/v.env.x, 2.3)); }
// n: the normal where it stands, t: the same normal before the land was bent. The warm light comes from the cloud side.
#ifndef NO_DEEP
float tones(float k) { // light in steps, with edges a pixel or two soft
    float b = v.st[0].y, q = clamp(k,0.0,1.0)*b, i = floor(q), e = clamp(fwidth(q)*1.5, 0.02, 0.4);
    return clamp((i + smoothstep(1.0 - e, 1.0, q - i) + 0.35)/(b + 0.35), 0.0, 1.0);
}
vec3 daylight(vec3 n, vec3 t, float y) {
    float up = t.y*v.env.w, k = max(dot(n,v.sun.xyz),0.0), lit = g_sun;
    if (v.st[2].y > 0.5) {
        float w = dot(n,v.sun.xyz)*0.5 + 0.5;
        k = mix(k, w*w, v.st[0].z);
        if (v.st[0].y > 0.5) k = tones(k);
        lit = v.st[0].y > 0.5 ? smoothstep(0.45, 0.55, g_sun) : g_sun;
    }
    vec3 a = k*v.pal[7].rgb*lit*g_sunC + ((0.5-0.5*up)*v.pal[8].rgb + (0.5+0.5*up)*v.pal[9].rgb + vec3(0.10,0.11,0.13)*(1.0-0.5*v.pal[0].w))*g_open;
    if (v.bodies.w > 0.5)
        for (int i = 0; i < int(v.bodies.x + 0.5); i++) a += max(dot(n, v.orb[i*6].xyz), 0.0)*v.orb[i*6+1].rgb*v.orb[i*6+2].w*g_sunC*(v.cave.x > 0.5 ? g_open : 1.0);
    if (v.st[2].y > 0.5) a *= 0.84*mix(vec3(1), mix(v.st[3].rgb*2.0 + 0.30, vec3(1.04), clamp(k*lit*1.6, 0.0, 1.0)), v.st[3].w);
    return a * mix(0.70, 1.0, smoothstep(-6.0, 40.0, (v.env.y - y)*v.env.w)) + g_glow;
}
#endif
#include "style.glsl"
