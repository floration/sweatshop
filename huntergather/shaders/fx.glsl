// Tricks of the Wii years, included by common.glsl: small pictures that slide, turn and swap, pictures that push other pictures around, and reflections painted in advance.
// The stack is painted by src\fx.h at the start. 0 ripples: red and green push, blue height, alpha glitter. 1 red caustics, green clouds, blue foam, alpha grain. 2 a ball outdoors, 3 a ball in the museum, 4 four frames of a twinkle
layout(set = 0, binding = 11) uniform sampler2DArray fx;
const float WL = -0.35;
// two layers of the ripple picture sliding across each other: how far to push another lookup, about -1 to 1
vec2 ripple(vec2 p) { float t = u.cam.w; vec2 a = texture(fx, vec3(p * 0.23 + vec2(t * 0.020, t * 0.013), 0.0)).rg, b = texture(fx, vec3(p.yx * 0.37 + vec2(-t * 0.017, t * 0.026), 0.0)).rg; return a + b - 1.0; }
float caustic(vec2 p) { float t = u.cam.w; vec2 w = ripple(p * 0.8) * 0.045; float a = texture(fx, vec3(p * 0.17 + w + vec2(t * 0.016, t * 0.006), 1.0)).r, b = texture(fx, vec3(p.yx * 0.21 - w + vec2(-t * 0.012, t * 0.015), 1.0)).r; return min(a, b) * 1.1 + a * b * 0.9; }
float cloudShade(vec2 p) { return smoothstep(0.50, 0.72, texture(fx, vec3(p / 58.0 + vec2(u.cam.w * 0.0045, u.cam.w * 0.0018), 1.0)).g); }
// the sphere map: what a shiny ball at this place would show, turned by the way it leans towards the camera
vec3 ball(vec3 n, vec3 v, vec2 push) {
    vec3 r = reflect(-v, n), e = vec3(dot(r, u.camR.xyz), dot(r, u.camU.xyz), -dot(r, u.camF.xyz)); float m = 2.0 * sqrt(max(e.x * e.x + e.y * e.y + (e.z + 1.0) * (e.z + 1.0), 1e-4)); vec2 q = vec2(e.x, -e.y) / m * 0.96 + 0.5 + push;
    vec3 c = texture(fx, vec3(clamp(q, 0.01, 0.99), 2.0 + u.camF.w)).rgb; c *= c; return c * mix(u.skyC.rgb / 0.671 * mix(u.skyC.w, 1.0, 0.12), u.mood.rgb, u.camF.w);
}
