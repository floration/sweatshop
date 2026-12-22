#version 460
// lays the traced stone over the scene. Colors purer than a screen can show are eased toward gray until they fit
layout(set = 1, binding = 0) uniform sampler2D acc;
layout(location = 0) out vec4 o;
void main() { vec4 s = texelFetch(acc, ivec2(gl_FragCoord.xy), 0); if (s.a <= 0.) discard; vec3 c = s.rgb; float y = max(dot(c, vec3(.2126, .7152, .0722)), 0.), lo = min(c.r, min(c.g, c.b)); if (lo < 0.) c = mix(vec3(y), c, y / max(y - lo, 1e-6));
    c = max(c, 0.); float top = max(c.r, max(c.g, c.b)); c = mix(c, vec3(top), .55 * smoothstep(1.2, 14., top));   // a flash too bright to hold its color burns out toward white, as on film
    o = vec4(c, min(s.a, 1.)); }
