// The peephole around the player, from crabfox: a bubbly hole with a white rim in whatever stands in front. u.who.w: its radius in meters at the player, 0 when it is shut (see src\peep.inc)
const float PEEP_Y = 0.80;
vec3 peepAt() { return u.who.xyz + vec3(0, PEEP_Y, 0) - u.cam.xyz; }
// dir: from the camera, length 1. x: how far outside of the hole, in meters at the player, y: how wide the rim is there.
// The whole shape boils: it is drawn anew 8 times a second like hand-drawn animation, a bit bigger or smaller, shoved off its middle, with other bubbles
vec2 peepEdge(vec3 dir) {
    vec3 C = peepAt(); float b = mod(floor(u.cam.w * 8.0), 4096.0), t = b / 8.0, W = u.who.w; vec3 q = C - dir * dot(C, dir);
    vec2 p = vec2(dot(q, u.camR.xyz), dot(q, u.camU.xyz)) + (vec2(h21(vec2(b, 53.0)), h21(vec2(b, 61.0))) - 0.5) * W * 0.14; float a = atan(p.y, p.x), h1 = h21(vec2(b, 17.0)) * 6.2832, h2 = h21(vec2(b, 29.0)) * 6.2832, h3 = h21(vec2(b, 41.0)) * 6.2832;
    float R = 1.0 + (0.08 + 0.06 * h21(vec2(b, 83.0))) * abs(sin(a * 4.0 + h1 * 0.25 + t * 0.9)) + 0.05 * sin(a * 7.0 - t * 2.3 + h2 * 0.3) + 0.03 * sin(a * 11.0 + t * 3.1);
    R = R * (1.0 + (h21(vec2(b, 71.0)) - 0.5) * 0.14) + 0.07 * sin(a * 5.0 + h1) + 0.05 * sin(a * 9.0 + h2);
    return vec2(length(p) - R * W, min(W, 1.3) * (0.075 + 0.015 * sin(a * 9.0 + h3)));
}
