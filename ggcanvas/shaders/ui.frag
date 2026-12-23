#version 460
layout(binding = 9) uniform sampler2D font;
layout(binding = 20) uniform sampler2D pic;
layout(binding = 21) uniform sampler2D room; // the 3D view of the scene, drawn when vb.x is -3
layout(binding = 25) uniform sampler2D shot; // the capture preview, -4
layout(location = 0) in vec2 vu; layout(location = 1) in vec4 vc; layout(location = 2) flat in vec4 vb;
layout(location = 0) out vec4 o;
// vb: half width, half height, corner radius, outline width. A negative half width means a glyph, or, below -1.5, the
// reference picture, with the size of the copy to look at in the second number.
void main() {
    if (vb.x < -3.5) { o = vec4(textureLod(shot, vu, 0.0).rgb, vc.a); return; }
    if (vb.x < -2.5) { o = vec4(textureLod(room, vu, 0.0).rgb, vc.a); return; }
    if (vb.x < -1.5) { o = vec4(textureLod(pic, vu, vb.y).rgb, vc.a); return; }
    if (vb.x < 0.0) { o = vec4(vc.rgb, vc.a * textureLod(font, vu, 0.0).r); return; }
    vec2 q = abs(vu) - vb.xy + vb.z; float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - vb.z;
    if (vb.w > 0.0) d = abs(d + vb.w * 0.5) - vb.w * 0.5;
    o = vec4(vc.rgb, vc.a * clamp(0.5 - d, 0.0, 1.0));
}
