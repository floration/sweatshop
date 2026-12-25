#version 450
// "Flat, from the future": the picture and nothing else. The television is in the crt_ files.
layout(set = 0, binding = 0) uniform sampler2D pic;
layout(push_constant) uniform PC { vec2 win, off, size; float hdr; } pc;
layout(location = 0) out vec4 o;
const vec2 RES = vec2(1024.0, 768.0);

void main() {
    vec2 uv = (gl_FragCoord.xy - pc.off) / pc.size;
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) { o = vec4(0, 0, 0, 1); return; }
    vec2 p = uv * RES, k = max(pc.size / RES, vec2(1.0)), f = fract(p) - 0.5, r = 0.5 - 0.5 / k;   // sharp pixels, but with soft seams, so any window size looks even
    vec3 c = texture(pic, (floor(p) + 0.5 + (f - clamp(f, -r, r)) * k) / RES).rgb;
    if (pc.hdr > 0.0) c = pc.hdr * mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), greaterThan(c, vec3(0.04045)));   // an HDR monitor wants light, as bright as Windows shows white
    o = vec4(c, 1);
}
