#version 460
layout(location = 0) in vec2 vUv; layout(location = 1) in vec4 vC; layout(location = 2) flat in vec4 vB; layout(location = 0) out vec4 o;
layout(binding = 22) uniform sampler2D font; layout(binding = 23) uniform sampler2D pics;
// b.x: 0 plain, 1 letter, 2 rounded box (uv in pixels from its middle, b.yz half size, b.w corner), 3 its outline, 4 color field, 5 rainbow, 6 picture, 7 soft shadow
vec3 hue(float h) { return clamp(abs(fract(h + vec3(0, 2, 1) / 3.0) * 6.0 - 3.0) - 1.0, 0.0, 1.0); }
void main() {
    int k = int(vB.x + .5); o = vC; if (k == 1) o.a *= texture(font, vUv).r;
    else if (k == 2 || k == 3 || k == 7) { vec2 q = abs(vUv) - vB.yz + vB.w; float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - vB.w; o.a *= k == 7 ? pow(clamp(.5 - d / 26.0, 0.0, 1.0), 2.0) : clamp(.5 - (k == 3 ? abs(d + .5) - .5 : d), 0.0, 1.0); }
    else if (k == 4) o.rgb = pow(mix(vec3(1), hue(vB.y), vUv.x) * (1.0 - vUv.y), vec3(1)); else if (k == 5) o.rgb = hue(vUv.x); else if (k == 6) o.rgb = texture(pics, vUv).rgb * vC.rgb;
}
