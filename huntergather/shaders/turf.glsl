// The color of the painted grass at a place, shared by the ground and by the blades that stand on it, so they belong together
vec3 turf(vec2 p, float out_, out float lu, out float nz) {
    vec3 g = texture(tex, vec3(p / 3.1, float(L_GRASS))).rgb; lu = dot(g, vec3(0.21, 0.72, 0.07)); nz = fb(p * 0.55); g *= nz * 0.9 + 0.58; g = mix(g, texture(tex, vec3(p / 7.3, float(L_GRASS))).rgb * 1.05, 0.25);
    vec4 se = u.seas * out_; float l = dot(g, vec3(0.21, 0.72, 0.07)); g = mix(g, g * vec3(1.02, 1.10, 0.90), se.x); g = mix(g, mix(g, l * hue(0xffcf70u), 0.72), se.z); return mix(g, l * hue(0xffd4a7u), se.w * 0.6);
}
vec3 turfAt(vec2 p, vec3 g) {      // every far place has its own idea of grass
    if (isAt(DESERT)) g *= vec3(1.12, 1.0, 0.72); if (isAt(JUNGLE)) g *= mix(vec3(0.50, 0.74, 0.46), vec3(0.78, 0.98, 0.55), smoothstep(0.3, 0.7, vn(p * 0.21))); if (isAt(REEF)) g *= vec3(0.55, 0.90, 0.72); if (isAt(SWAMP)) g = mix(g, dot(g, vec3(0.21, 0.72, 0.07)) * mix(hue(0x5ac949u), hue(0xffad5bu), 0.43), 0.86) * mix(vec3(0.72, 0.66, 0.52), vec3(0.52, 0.56, 0.42), smoothstep(0.3, 0.7, vn(p * 0.21))); return g;
}
