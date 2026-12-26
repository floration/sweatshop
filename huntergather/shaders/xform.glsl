layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in vec2 aUv; layout(location = 3) in vec4 aC; layout(location = 4) in uvec4 aM;   // aM: texture, mapping (0 uv, 1 from three sides, 2 leaf card), gloss, how much sky it sees
layout(push_constant) uniform P { vec4 r0, r1, r2, k; } pc;   // three rows, then: glow, shake, wing angle, then 1 = may fade in front of the player, plus twice what it is: 0 a thing, 1 scenery, 2 to 9 leafy, 10 to 17 fruit tree, 18 lamp post, 19 stall, 20 a firefly. 100 and more: a shard of something broken, below zero: a photo; y and z mean something else for those, see world.frag
vec3 local() {
    vec3 p = aP; if (pc.k.z != 0.0 && pc.k.w < 99.0 && abs(p.x) > 0.055) { float a = pc.k.z * sign(p.x), c = cos(a), s = sin(a); p = vec3(p.x * c - (p.y - 0.06) * s, p.x * s + (p.y - 0.06) * c + 0.06, p.z); }   // wings
    return p;
}
vec3 place(vec3 p, float time) {
    vec3 w = vec3(dot(pc.r0, vec4(p, 1)), dot(pc.r1, vec4(p, 1)), dot(pc.r2, vec4(p, 1)));
    if (aM.y == 2u) { float t = time * 1.6 + w.x * 0.7 + w.z * 0.5; w += vec3(sin(t), 0.4 * sin(t * 1.7 + w.y * 3.0), cos(t * 0.8)) * (0.014 + 0.022 * u.wx.w); }
    if (pc.k.y != 0.0 && pc.k.w < 99.0 && pc.k.w > -99.0) w.xz += vec2(sin(time * 34.0), cos(time * 29.0) * 0.6) * pc.k.y * p.y * 0.03; return w;
}
