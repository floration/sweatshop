#version 460
// jagged edges are smoothed (FXAA, short version) and the corner shading of the last pass is blurred and laid on
layout(set = 0, binding = 1) uniform sampler2D dep;
layout(set = 0, binding = 2) uniform sampler2D ldr;
layout(location = 0) in vec2 U;
layout(location = 0) out vec4 o;
float L(vec3 c) { return dot(c, vec3(.299, .587, .114)); }
void main() {
    vec2 px = 1. / vec2(textureSize(ldr, 0));
    vec4 m = textureLod(ldr, U, 0.);
    float nw = L(textureLod(ldr, U + vec2(-1, -1) * px, 0.).rgb), ne = L(textureLod(ldr, U + vec2(1, -1) * px, 0.).rgb), sw = L(textureLod(ldr, U + vec2(-1, 1) * px, 0.).rgb), se = L(textureLod(ldr, U + vec2(1, 1) * px, 0.).rgb), lm = L(m.rgb);
    float lo = min(lm, min(min(nw, ne), min(sw, se))), hi = max(lm, max(max(nw, ne), max(sw, se)));
    vec3 c = m.rgb;
    if (hi - lo > max(.03, hi * .10)) {
        vec2 d = vec2(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));
        float r = max((nw + ne + sw + se) * .03125, .0078), k = 1. / (min(abs(d.x), abs(d.y)) + r);
        d = clamp(d * k, -8., 8.) * px;
        vec3 a = .5 * (textureLod(ldr, U + d * (1. / 3. - .5), 0.).rgb + textureLod(ldr, U + d * (2. / 3. - .5), 0.).rgb);
        vec3 b = a * .5 + .25 * (textureLod(ldr, U - d * .5, 0.).rgb + textureLod(ldr, U + d * .5, 0.).rgb);
        float lb = L(b);
        c = lb < lo || lb > hi ? a : b;
    }
    float z = textureLod(dep, U, 0.).r;
    if (z > .0002) { // nothing is darkened in the sky or beyond 220 m
        float s = m.a * .02, w = .02; // its own value counts too: a twig one pixel wide has no neighbors
        for (int i = 0; i < 4; i++) { // the sixteen pixels of one round of the pattern, four at a time
            vec2 q = U + (vec2(i & 1, i >> 1) * 2. - 1.5) * px;
            vec4 k = exp(-abs(textureGather(dep, q) - z) * 30. / z);
            s += dot(textureGather(ldr, q, 3), k), w += dot(k, vec4(1));
        }
        c *= mix(1., s / w, .85);
    }
    float r = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715))));
    o = vec4(c + (r - .5) / 255., 1);
}
