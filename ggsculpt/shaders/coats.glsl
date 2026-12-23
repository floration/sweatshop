// coats.glsl - how paint and glaze are packed into a cell, and what the glazes are.
float topThick(uint a) { return float(a >> 24); }
uint packTop(uint a, float t) { return (a & 0x00ffffffu) | uint(clamp(t, 0.0, 255.0)) << 24; }
// Pigment: color with a square root curve, opacity in 7 bits, and one bit for "stands the fire"
float pigOp(uint c) { return float(c >> 25) / 127.0; }
bool pigFired(uint c) { return (c >> 24 & 1u) != 0u; }
vec3 pigCol(uint c) { vec3 v = vec3(c & 255u, c >> 8 & 255u, c >> 16 & 255u) / 255.0; return v * v; }
uint packPig(vec3 c, float op, bool f) { uvec3 v = uvec3(sqrt(clamp(c, 0.0, 1.0)) * 255.0 + .5); return v.x | v.y << 8 | v.z << 16 | (f ? 1u << 24 : 0u) | uint(clamp(op, 0.0, 1.0) * 127.0 + .5) << 25; }
uint setOp(uint c, float op) { uint o = uint(clamp(op, 0.0, 1.0) * 127.0 + .5); return o == 0u ? 0u : (c & 0x01ffffffu) | o << 25; }
uint heatByte(float h) { return uint(clamp(h / 1400.0, 0.0, 1.0) * 255.0 + .5) << 16; }

// 0 clear, 1 celadon, 2 tenmoku, 3 cobalt, 4 copper red, 5 titanium white, 6 shino, 7 jade, 8 mirror black, 9 honey, 10 turquoise, 11 satin white, 12 ash
const float GLAZE_T[13] = float[13](1060.0, 1240.0, 1250.0, 1220.0, 1250.0, 1220.0, 1230.0, 1060.0, 1200.0, 1060.0, 1040.0, 1220.0, 1240.0);
const float GLAZE_RUN[13] = float[13](.5, .7, .9, .8, 1.0, .5, .2, .9, .6, .9, .8, .1, 1.4);
const vec3 GLAZE_ABS[13] = vec3[13](vec3(.03, .03, .05), vec3(.95, .35, .62), vec3(1.6, 2.8, 4.6), vec3(4.6, 2.9, .55), vec3(.9, 5.2, 4.6), vec3(.06, .07, .1), vec3(.18, .5, .9), vec3(3.4, .75, 1.9), vec3(9.0, 9.0, 8.6), vec3(.35, 1.2, 4.2), vec3(3.6, .5, .55), vec3(.1, .1, .12), vec3(.7, .5, 1.5));
const vec3 GLAZE_OPQ[13] = vec3[13](vec3(0), vec3(.05), vec3(.02, .01, .005), vec3(.015, .03, .1), vec3(.1, .012, .012), vec3(.9), vec3(.72, .6, .48), vec3(.02, .08, .05), vec3(.004), vec3(.06, .03, .006), vec3(.03, .22, .24), vec3(.85, .84, .81), vec3(.2, .2, .11));
const float GLAZE_COVER[13] = float[13](.0, .12, .35, .3, .35, .92, .85, .15, .6, .1, .45, .95, .3);
const float GLAZE_ROUGH[13] = float[13](.05, .07, .06, .05, .05, .09, .32, .05, .04, .05, .06, .42, .14);
const vec3 GLAZE_THIN[13] = vec3[13](vec3(1), vec3(1), vec3(.42, .14, .035), vec3(.5, .4, .32), vec3(.78, .72, .62), vec3(.72, .5, .32), vec3(.6, .22, .07), vec3(1), vec3(.16, .07, .03), vec3(1), vec3(.7, .6, .5), vec3(.82, .74, .62), vec3(.6, .45, .28));
const vec3 GLAZE_RAW[13] = vec3[13](vec3(.85), vec3(.72, .76, .7), vec3(.55, .32, .22), vec3(.58, .56, .66), vec3(.66, .72, .66), vec3(.88), vec3(.84, .8, .74), vec3(.6, .7, .6), vec3(.3, .26, .25), vec3(.75, .62, .42), vec3(.6, .74, .72), vec3(.86), vec3(.66, .63, .55));
