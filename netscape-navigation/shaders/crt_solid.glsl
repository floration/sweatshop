// The shape of the television: one height map for the glass, the bezel and the cabinet. Used by crt_bake.frag and crt_bakeglass.frag.
const float FACE = -0.035;                                                   // the front of the cabinet is this far behind the middle of the glass

// The light in the room: a warm lamp up left, a window up right that changes with the time of day (src/crt_daylight.h), and what
// bounces off the walls
const vec3 KEY = vec3(-0.40, -0.66, 0.64), SKY = vec3(0.62, -0.30, 0.725);   // toward the lamp and toward the window, length 1
const vec3 KEYCOLOR = vec3(1.0, 0.91, 0.78);
vec3 keyLight() { return KEYCOLOR * m.room.x; }
vec3 skyLight() { return m.sky.rgb; }
vec3 bounced() { return m.air.rgb; }

float box(vec2 p, vec2 h, float r) { vec2 d = abs(p) - h + r; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - r; }
float cabinetBox(vec2 p) { return box(p - vec2(0, min(0.0, 1.109 - m.cab.y)), m.cab.xy, m.cab.z); }   // it stands on the desk, which only a tall window shows
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f *= f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

// the bezel goes down to the glass, and the glass is deeper in the corners, so the slope is wider there
float slopeWidth(float gz) { return clamp(0.040 + 0.30 * (FACE - gz - 0.050), 0.036, 0.100); }

struct Side { float seam, slot, area, button; };                             // loudspeakers and power button, only when the window is wide enough
vec2 buttonAt() { return vec2((ASP + 0.150 + m.cab.x) * 0.5, 0.66); }        // its middle
// The power light, a round LED in a drilled hole: under the button, or under the screen when the window is too narrow to show the button
const float LED = 0.0135, HOLE = LED + 0.0016, CHAMFER = 0.0042;             // radius of the lens and of its hole, width of the slope around it
vec2 ledAt() { return m.cab.w > 0.5 ? buttonAt() + vec2(0, 0.088) : vec2(ASP * 0.90, 1.0 + m.arc.z + 0.021); }
Side sides(vec2 p) {
    float inside = ASP + 0.150, mid = (inside + m.cab.x) * 0.5, w = (m.cab.x - inside) * 0.5;
    vec2 q = vec2(abs(p.x) - mid, p.y);
    Side s;
    s.seam = abs(abs(p.x) - inside + 0.012);
    s.area = box(q - vec2(0, -0.16), vec2(w - 0.045, 0.66), 0.03);
    s.slot = max((abs(fract(q.y / 0.036) - 0.5) - 0.22) * 0.036, s.area);
    s.button = p.x > 0.0 ? box(p - buttonAt(), vec2(min(0.075, w * 0.45), 0.040), 0.016) : 1.0;
    return s;
}
float height(vec2 p) {
    float gz = glassZ(p), d = glassEdge(tubeAt(p));
    if (d < 0.0) return gz;
    float deep = FACE - gz, w = slopeWidth(gz), t = clamp(d / w, 0.0, 1.0);
    float h = gz + deep * (1.0 - pow(1.0 - t, 1.9)) - 0.014 * smoothstep(0.0065, 0.004, d);                      // a rounded slope, and at its foot the gap around the glass
    h += 0.0045 * exp(-pow((d - w - 0.005) / 0.0055, 2.0));                                                      // a bead where the slope meets the front
    float e = clamp(1.0 + cabinetBox(p) / 0.030, 0.0, 1.0);
    h -= 0.030 * (1.0 - sqrt(max(1.0 - e * e, 0.0)));                                                            // round outside edges
    h -= CHAMFER * clamp((HOLE + CHAMFER - length(p - ledAt())) / CHAMFER, 0.0, 1.0);
    if (m.cab.w > 0.5) {
        Side s = sides(p);
        h -= 0.012 * smoothstep(0.0055, 0.0015, s.seam);
        h -= 0.006 * smoothstep(0.004, -0.004, s.area);                                                          // the grille lies a little deeper than the front
        h -= 0.026 * smoothstep(0.0025, -0.0035, s.slot);
        h += 0.013 * smoothstep(0.006, -0.005, s.button) - 0.012 * smoothstep(0.004, 0.001, abs(s.button - 0.007));
    }
    return h;
}
// How much of a light can be seen from a place on the surface: 1 all of it, 0 nothing. Lights are large, so shadows get softer with distance
float shadow(vec2 p, float z, vec3 to, float soft) {
    float s = 1.0;
    vec2 dir = to.xy / to.z;
    for (int i = 1; i <= 16; i++) {
        float up = 0.0025 + 0.012 * float(i) * float(i) / 16.0;
        s = min(s, 0.5 + 0.5 * (z + up - height(p + dir * up)) / (soft * up + 0.0008));
        if (s <= 0.0) return 0.0;
    }
    s = clamp(s, 0.0, 1.0);
    return s * s * (3.0 - 2.0 * s);
}
float lampShadow(vec2 p, float z) { return m.room.x > 0.0 ? shadow(p, z, KEY, 0.16) : 0.0; }
float skyShadow(vec2 p, float z) { return m.sky.w > 0.0 ? mix(1.0, shadow(p, z, SKY, m.pane.w), m.sky.w) : 1.0; }
// GGX: the highlight of a surface with this roughness, for a lamp that is not a point. f0 = what it reflects when seen from the front
float shine(vec3 n, vec3 v, vec3 l, float rough, float f0) {
    vec3 h = normalize(v + l);
    float a = rough * rough + 0.012, a2 = a * a, k = a * 0.5;
    float nh = max(dot(n, h), 0.0), nl = max(dot(n, l), 0.0), nv = max(dot(n, v), 0.05);
    float q = nh * nh * (a2 - 1.0) + 1.0, spread = a2 / (PI * q * q);
    float fresnel = f0 + (1.0 - f0) * pow(1.0 - max(dot(h, v), 0.0), 5.0);
    return spread * fresnel / (4.0 * (nl * (1.0 - k) + k) * (nv * (1.0 - k) + k)) * nl;
}
