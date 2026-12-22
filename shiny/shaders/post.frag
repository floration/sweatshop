#version 460
layout(set = 0, binding = 0) uniform sampler2D a; layout(set = 0, binding = 1) uniform sampler2D b; layout(push_constant) uniform P { vec4 p[2]; } k;
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {
    vec3 c = texture(a, uv).rgb + texture(b, uv).rgb * .55; vec2 q = uv - .5; c *= 1. - dot(q, q) * .85; c *= 1.05;
    c = (c * (2.51 * c + .03)) / (c * (2.43 * c + .59) + .14); c = pow(clamp(c, 0., 1.), vec3(1. / 2.2));
    c = mix(c, c * vec3(1.02, 1.0, .97), .6); c *= 1. - k.p[0].x; c += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - .5) / 200.; o = vec4(c, 1);
}
