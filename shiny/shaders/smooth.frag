#version 460
// Takes the grain out of the traced stone. Five rounds, each averaging every pixel with 24 others twice as far apart as the round before,
// but only with those that look through the same facets (guide.frag) and differ by no more than their own grain explains.
// The grain is measured, so as the rays add up there is less and less of it, and the smoothing fades by itself.
layout(set = 0, binding = 0) uniform sampler2D src;     // the round before: brightness, two color differences, variance of the brightness
layout(set = 0, binding = 1) uniform sampler2D guide;
layout(set = 0, binding = 2) uniform sampler2D acc;     // the raw picture
layout(set = 0, binding = 3) uniform sampler2D mom;
layout(push_constant) uniform PC { float round, spread, frames, last; } pc;   // spread: how much of one frame's grain is left in the average
layout(location = 0) out vec4 o;
vec3 toY(vec3 c) { return vec3(dot(c, vec3(.2126, .7152, .0722)), c.r - c.g, c.b - c.g); }
vec3 fromY(vec3 y) { float g = y.x - .2126 * y.y - .0722 * y.z; return vec3(g + y.y, g, g + y.z); }
float alike(vec4 a, vec4 b) { vec4 e = step(abs(a - b), vec4(.5 / 255.)); return e.x * (.02 + e.y * (.10 + e.z * (.33 + e.w * .55))); }   // the deeper two pixels share their way through the stone, the more they have in common
vec4 raw(ivec2 p) { vec4 c = texelFetch(acc, p, 0); return c.a > .02 ? vec4(toY(c.rgb / c.a), c.a) : vec4(0); }
float grain(ivec2 p) { vec3 m = texelFetch(mom, p, 0).xyz; return pc.spread * (pc.frames >= 6. ? max(m.x - m.y * m.y, 0.) : m.z); }   // the variance of the average so far
void main() {
    const ivec2 px = ivec2(gl_FragCoord.xy), top = textureSize(acc, 0) - 1; const float a0 = texelFetch(acc, px, 0).a; if (a0 <= .02) { o = vec4(0); return; } const vec4 g0 = texelFetch(guide, px, 0); const int round_ = int(pc.round + .5);
    if (round_ == 0) {   // measure the grain and tame single sparks
        vec4 c = raw(px); float s1 = 0., s2 = 0., sw = 0., hi = 0., v, aw = 0.;
        for (int y = -3; y <= 3; y++) for (int x = -3; x <= 3; x++) { ivec2 p = clamp(px + ivec2(x, y), ivec2(0), top); vec4 q = raw(p); if (q.w <= .02) continue; float w = alike(g0, texelFetch(guide, p, 0)) + (x == 0 && y == 0 ? 1e-3 : 0.); s1 += w * q.x; s2 += w * q.x * q.x; sw += w; if (x != 0 || y != 0) { if (max(abs(x), abs(y)) < 2) hi = max(hi, w > .1 ? q.x : 0.); aw += w; } }
        float m1 = 0., mw = 0.; const int R = pc.frames >= 6. ? 1 : 2; for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) { ivec2 p = clamp(px + ivec2(x, y), ivec2(0), top); float w = alike(g0, texelFetch(guide, p, 0)) + (x == 0 && y == 0 ? .2 : 0.); m1 += w * grain(p); mw += w; }
        s1 /= sw; v = m1 / mw; if (pc.frames < 6.) v = min(v, max(s2 / sw - s1 * s1, 0.));   // neighbors that agree better than that are not grainy
        if (aw > .5 && hi > 0. && c.x > hi * 1.5 + .05 && pc.frames < 24.) c.xyz *= (hi * 1.5 + .05) / c.x;
        o = vec4(c.xyz, v); return;
    }
    vec4 c = texelFetch(src, px, 0); float v = 0., vw = 0.; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { ivec2 p = clamp(px + ivec2(x, y), ivec2(0), top); vec4 q = texelFetch(src, p, 0); float w = (x == 0 ? 2. : 1.) * (y == 0 ? 2. : 1.) * (texelFetch(guide, p, 0).x == g0.x ? 1. : 0.); v += w * q.w; vw += w; } v = sqrt(max(v / max(vw, 1.), 0.));
    const int step_ = 1 << (round_ - 1); const float K[3] = float[3](.375, .25, .0625); const float sl = 1. / (3. * v + 1e-3 * abs(c.x) + 1e-5), sc = 1. / (8. * v + 3e-3 * abs(c.x) + 1e-5); vec3 sum = vec3(0); vec2 sw = vec2(0); float sv = 0.;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
        ivec2 p = px + ivec2(x, y) * step_; if (any(lessThan(p, ivec2(0))) || any(greaterThan(p, top))) continue; float k = K[abs(x)] * K[abs(y)]; vec4 q = texelFetch(src, p, 0); if (x != 0 || y != 0) k *= alike(g0, texelFetch(guide, p, 0)); if (k < 1e-5) continue;
        vec3 e = abs(q.xyz - c.xyz); float wl = k * exp(-e.x * sl), wc = k * exp(-e.x * sl * .5 - (e.y + e.z) * sc); sum += vec3(q.x * wl, q.yz * wc); sw += vec2(wl, wc); sv += wl * wl * q.w;
    }
    vec3 y = sum / vec3(sw.x, sw.y, sw.y); if (pc.last > .5) {   // what was taken out should be nothing but grain, which averages out to zero. If around here it does not, that was part of the picture: put it back
        float r = 0., rv = 0., rw = 0., gv = 0., step2 = 0.; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
            ivec2 p = clamp(px + ivec2(i, j), ivec2(0), top); vec4 g1 = texelFetch(guide, p, 0), s1 = texelFetch(src, p, 0); float w = i == 0 && j == 0 ? 1. : .8 * alike(g0, g1), gr = grain(p); if (texelFetch(acc, p, 0).a <= .02) continue;
            r += w * (raw(p).x - s1.x); rv += w * w * gr; rw += w; gv += w * gr; if (w < .1) { float e = s1.x - c.x; step2 = max(step2, e * e); } }
        y.x += r / rw * max(1. - 3. * rv / max(r * r, 1e-12), 0.); vec4 r0 = raw(px);
        y = mix(y, r0.xyz, .08 * step2 / max(gv / rw + .08 * step2, 1e-12)); }   // a pixel on an edge is a bit of both sides, which its rays know and its neighbors do not: trust whichever is likely to be less wrong
    o = pc.last > .5 ? vec4(fromY(y), 1.) : vec4(y, sv / (sw.x * sw.x));
}
