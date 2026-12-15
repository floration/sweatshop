// Per-mesh transform from push constants: a whole building sinks (off.xyz) and topples (angle off.w about a level
// axis through piv.xyz pointing along piv.w).
layout(push_constant) uniform PC { vec4 off; vec4 piv; } pc;
vec3 rotv(vec3 q) {
    if (pc.off.w == 0.0) return q;
    vec3 k = vec3(cos(pc.piv.w), 0.0, sin(pc.piv.w)); float s = sin(pc.off.w), co = cos(pc.off.w);
    return q * co + cross(k, q) * s + k * dot(k, q) * (1.0 - co);
}
vec3 xformPos(vec3 p) { return rotv(p - pc.piv.xyz) + pc.piv.xyz + pc.off.xyz; }
