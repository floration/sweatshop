// shared by the scene shaders
layout(std430, set = 0, binding = 0) readonly buffer SceneU { mat4 vp; mat4 lvp; vec4 cam; vec4 dim; vec4 sun; vec4 bg; };   // cam.w: seconds
layout(push_constant) uniform Push { vec4 pos; vec4 par; vec4 l0; vec4 l1; };   // pos.w: yaw   par: highlight, alpha, unused, unused   l0, l1: how hard each part of the instrument is sounding
#define M_PLAIN 0u
#define M_WOOD 1u
#define M_CHROME 2u
#define M_BRASS 3u
#define M_HEAD 4u
#define M_GLOSS 5u
#define M_TOLEX 6u
#define M_GRILLE 7u
#define M_SKIN 8u
#define M_EMIT 9u
#define M_SPARK 10u
#define M_ROOM 11u
#define M_FLAT 12u
#define M_KEYS 13u
float h21(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float vn(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { return vn(p) * 0.5 + vn(p * 2.1 + 7.3) * 0.27 + vn(p * 4.3 + 1.7) * 0.15 + vn(p * 8.7 + 3.1) * 0.08; }
