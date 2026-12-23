#version 450
layout(set = 0, binding = 3) uniform sampler2DArray tiles;
layout(set = 0, binding = 5) uniform sampler2D font;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 c;
layout(location = 2) in vec4 p;   // x mode (0 rounded box, 1 letter, 2 tile), then half size and radius, or the layer
layout(location = 0) out vec4 o;
void main() {
    if (p.x < 0.5) { vec2 d = abs(uv) - p.yz + p.w; float s = length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - p.w; float a = clamp(0.5 - s / max(fwidth(s), 1e-4), 0.0, 1.0); o = vec4(c.rgb, c.a * a); }
    else if (p.x < 1.5) o = vec4(c.rgb, c.a * smoothstep(0.12, 0.75, texture(font, uv).r));
    else { vec4 t = texture(tiles, vec3(uv, p.y)); o = vec4(t.rgb * c.rgb, c.a * t.a); }
}
