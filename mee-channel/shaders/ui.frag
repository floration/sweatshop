#version 460
layout(set = 0, binding = 2) uniform sampler2D font;
layout(location = 0) in vec2 uv; layout(location = 1) in vec4 col; layout(location = 2) flat in vec3 k;
layout(location = 0) out vec4 o;
void main() {
    float a = 1; vec3 c = col.rgb; int mode = int(k.x);
    if (mode == 1) { // glyph: signed distance to the edge of the cut. k.y: grow, k.z: softness
        float d = (0.5 - texture(font, uv).r) * 4.4 - k.y, w = max(fwidth(d), 1e-4); a = k.z > 0 ? pow(clamp(1 - d / k.z, 0, 1), 2) : clamp(0.5 - d / w, 0, 1); }
    else if (mode == 2) { float d = length(uv), w = fwidth(d); a = clamp((1 - d) / w, 0, 1) * (k.y > 0 ? clamp((d - k.y) / w, 0, 1) : 1); }   // disc or ring
    else if (mode == 3) { a = smoothstep(1.0, 0.0, abs(uv.x)) * smoothstep(1.0, 0.55, abs(uv.y)); }                                                // soft band
    o = vec4(c, col.a * a);
}
