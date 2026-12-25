// What every pass of the television shares: the materials (struct CrtMat in src/crt.h, same order), the pictures it may
// read, and the shape of the tube. Lengths are in half screen heights: the picture is 2 tall, the middle is 0, 0, y goes down.
layout(set = 0, binding = 0, std140) uniform Mat {
    vec4 win;     // window width, height; corner of the picture
    vec4 pic;     // picture width, height in window dots; picture rows per scan line; seconds since the last frame
    vec4 tube;    // radius of the glass, distance of the eye, barrel error of the yoke, corner radius of the glass
    vec4 arc;     // half angles the picture covers across and down; how far the glass goes on past the picture; dispersion of the glass
    vec4 beam;    // width of the beam when dark, when bright (1 = one scan line); brightness; gamma of the gun
    vec4 mask;    // kind (0 dots, 1 grille, 2 slots), width of one RGB group in window dots, depth, damper wires
    vec4 glow;    // light spread inside the glass, light spread over the whole tube, unlit phosphor, tint of the glass
    vec4 conv;    // red gun x, y and blue gun x, y: how far they miss in the corners, in picture dots
    vec4 sync;    // line jitter, slow wobble, bent first lines (all in picture dots); phase of the wobble
    vec4 sig;     // noise, ghost, how late the ghost is in picture dots, ringing
    vec4 keep;    // what is left of red, green, blue after one frame; the slow tail
    vec4 power;   // brightness of the supply now, depth of the hum bar, where the bar is; warm-up 0..1
    vec4 cab;     // half size of the cabinet, radius of its corners, 1 when there is room for loudspeakers
    vec4 seed;    // four random numbers, new every frame
} m;
layout(set = 0, binding = 1) uniform sampler2D texA;
layout(set = 0, binding = 2) uniform sampler2D texB;
layout(set = 0, binding = 3) uniform sampler2D texC;
const vec2 RES = vec2(1024.0, 768.0);
const float ASP = 4.0 / 3.0;

vec2 fromMiddle(vec2 frag) { return (frag - m.win.zw - m.pic.xy * 0.5) / (m.pic.y * 0.5); }
float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }

// From a place in the window to a place on the picture, -1..1. tubeAt() in src/crt.h does the same for the mouse: change both.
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
