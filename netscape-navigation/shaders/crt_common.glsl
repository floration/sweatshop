// What every pass of the television shares: the materials (struct CrtMat in src/crt_material.h, same order), the pictures it may
// read, and the shape of the tube. Lengths are in half screen heights: the picture is 2 tall, the middle is 0, 0, y goes down,
// z comes toward the viewer and is 0 where the glass is closest.
layout(set = 0, binding = 0, std140) uniform Mat {
    vec4 win;     // window width, height; corner of the picture
    vec4 pic;     // picture width, height in window dots; picture rows per scan line; seconds since the last frame
    vec4 tube;    // radius of the glass, distance of the eye, barrel error of the yoke, corner radius of the glass
    vec4 arc;     // half angles the picture covers across and down; how far the glass goes on past the picture; dispersion of the glass
    vec4 beam;    // width of the beam when dark, when bright (1 = one scan line); brightness; gamma of the gun
    vec4 mask;    // kind (0 dots, 1 grille, 2 slots), dots of the desktop that share one RGB group, depth, damper wires
    vec4 glow;    // light that spreads inside the glass, light that is thrown back from its front as a ring, unlit phosphor, tint of the glass
    vec4 conv;    // red gun x, y and blue gun x, y: how far they miss in the corners, in picture dots
    vec4 sync;    // line jitter, slow wobble, bent first lines (all in picture dots); phase of the wobble
    vec4 sig;     // noise, ghost, how late the ghost is in picture dots, ringing
    vec4 keep;    // what is left of red, green, blue after one frame; the slow tail
    vec4 power;   // brightness of the supply now, depth of the hum bar, where the bar is; warm-up 0..1
    vec4 cab;     // half size of the cabinet, radius of its corners, 1 when there is room for loudspeakers
    vec4 seed;    // four random numbers, new every frame
    vec4 lamp;    // how much of the new light goes into the light picture, and into the four lamps; 1 when the lamps are known; strength of the light of the screen on its surroundings
    vec4 show;    // exposure, bloom, white of an HDR monitor in units of 80 nits (0 = an ordinary monitor), its brightest value
    vec4 qual;    // quality 1..3, samples across one dot of the baked pictures, half width of the window, 1 = without the glass
    vec4 look;    // darker corners, shadow of the damper wires, how much a white picture pulls the supply down; reflection of the glass (1 = no coating)
    vec4 plastic; // yellowing, roughness, scratches, part of the surface with a speck of dust on it
    vec4 wear;    // dirt in the corners, how much the bezel mirrors, smears on the glass
    vec4 room;    // brightness of the lamp, of the power light
    vec4 res;     // size of the desktop in dots
    vec4 sky;     // light that comes through the window; how much of it throws shadows
    vec4 pane;    // the window itself, as the glass mirrors it; how soft those shadows are
    vec4 air;     // light that has bounced off the walls and comes from everywhere
    vec4 scan;    // size of the picture across and down (1 = normal), radius of the spot in picture heights; 0 normal, 1 it falls together, 2 no beam
    vec4 guns;    // current of the red, green and blue gun
} m;
layout(set = 0, binding = 1) uniform sampler2D texA;
layout(set = 0, binding = 2) uniform sampler2D texB;
layout(set = 0, binding = 3) uniform sampler2D texC;
layout(set = 0, binding = 4) uniform sampler2D texD;
layout(set = 0, binding = 5) uniform sampler2D texE;
layout(set = 0, binding = 6) uniform sampler2D texF;
#define RES m.res.xy
const float ASP = 4.0 / 3.0, PI = 3.14159265;
const vec2 LITBOX = vec2(ASP, 1.0) * 1.03;                 // half size of the part of the window that the light picture covers

vec2 fromMiddle(vec2 frag) { return (frag - m.win.zw - m.pic.xy * 0.5) / (m.pic.y * 0.5); }
float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }

// From a place in the window to a place on the picture, -1..1. tubeAt() in src/crt_tube.h does the same for the mouse: change both.
// The eye looks at a sphere from the distance tube.y; the glass touches the window in the middle. The picture is painted at
// even angles from the middle of that sphere, so it gets narrower toward the edges and its sides bulge. The yoke adds its own error.
vec3 onGlass(vec2 p) {                                    // where the line of sight meets the sphere, seen from its middle, length 1
    float R = m.tube.x, D = m.tube.y, a = dot(p, p) + D * D, b = (D + R) * D, c = D * (D + 2.0 * R);
    float t = (b - sqrt(max(b * b - a * c, 0.0))) / a;
    return vec3(p * t, D + R - D * t) / R;
}
vec2 tubeAt(vec2 p) {
    vec3 n = onGlass(p); vec2 q = atan(n.xy, n.zz) / m.arc.xy;
    return q * (1.0 + m.tube.z * q.yx * q.yx);
}
// Distance from the edge of the glass, in half screen heights; negative is on the glass.
float glassEdge(vec2 b) {
    vec2 h = vec2(ASP, 1.0) + m.arc.z, d = abs(b * vec2(ASP, 1.0)) - h + m.tube.w;
    return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - m.tube.w;
}
float glassZ(vec2 p) { return m.tube.x * (onGlass(p).z - 1.0); }
