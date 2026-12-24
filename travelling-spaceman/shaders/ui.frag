#version 450
layout(set = 0, binding = 2) uniform sampler2D font;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 c;
layout(location = 2) in vec4 p; // x: 0 box, 1 letter, 2 starburst
layout(location = 0) out vec4 o;
void main() {
    float a = c.a;
    if (p.x < 0.5) { vec2 d = abs(uv) - p.yz + p.w; float s = length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - p.w, w = fwidth(s) * 0.75 + 1e-4; a *= 1.0 - smoothstep(-w, w, s); }
    else if (p.x < 1.5) { float s = texture(font, uv).r, w = max(fwidth(s) * 0.7, 0.002); a *= smoothstep(0.5 - p.y - w, 0.5 - p.y + w, s); }
    else { float r = length(uv), an = atan(uv.y, uv.x) + p.w; float k = p.y, s = abs(fract(an / 6.28318 * k) - 0.5) * 2.0; float R = mix(p.z, 1.0, pow(s, 1.6)); float w = fwidth(r) + 1e-4; a *= 1.0 - smoothstep(R - w, R + w, r); }
    o = vec4(c.rgb, a);
}
