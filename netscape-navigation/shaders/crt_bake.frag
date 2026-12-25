#version 450
#extension GL_GOOGLE_include_directive : require
// Baked once for every size of the window, never per frame: the cabinet, the room and everything about them that does not depend on
// what the screen shows. crt_frame.frag puts it together with the light of the screen. The place, the lamp and the eye never move,
// so shadows, ambient occlusion and the way of the light from each quarter of the screen can be as good as they like.
#include "crt_common.glsl"
#include "crt_solid.glsl"
#include "crt_room.glsl"
layout(location = 0) out vec4 o0;                                            // light of the room, cover
layout(location = 1) out vec4 o1;                                            // root of the color, turned toward the screen
layout(location = 2) out vec4 o2;                                            // root of 4 x the share of each lamp

// a few scratches: thin lines at random places, each in its own cell
float scratches(vec2 p) {
    float s = 0.0;
    for (int k = 0; k < 2; k++) {
        vec2 q = p * (k == 0 ? 3.1 : 4.7) + float(k) * 17.0, i = floor(q), f = fract(q) - 0.5;
        if (hash(i + 9.0) > 0.42) continue;
        float a = hash(i) * 6.28, l = 0.10 + 0.30 * hash(i + 5.0);
        f -= (vec2(hash(i + 2.0), hash(i + 3.0)) - 0.5) * 0.4;
        vec2 d = vec2(cos(a), sin(a));
        float u = dot(f, d), v = dot(f, vec2(-d.y, d.x)) + u * u * 0.3;
        s += smoothstep(0.0055, 0.0015, abs(v)) * smoothstep(l, l * 0.5, abs(u));
    }
    return min(s, 1.0);
}
// ambient occlusion: how much of the sky over this place is left by the shape around it
float openSky(vec2 p, float h) {
    float hid = 0.0;
    for (int i = 0; i < 20; i++) {
        float a = float(i) * 2.39996, r = 0.006 + 0.085 * float(i) * float(i) / 400.0;
        hid += clamp((height(p + vec2(cos(a), sin(a)) * r) - h) / r, 0.0, 1.4);
    }
    return clamp(1.0 - hid / 20.0 * 1.25, 0.05, 1.0);
}
// The power light. A green LED of 1997 is a yellowish green chip, cast into cloudy green resin with a round top. n = the plastic there
const vec3 LEDGREEN = vec3(0.26, 1.0, 0.055);
void powerLight(vec2 p, vec3 n, vec3 v, inout Look o) {
    vec2 q = (p - ledAt()) / LED;
    float r = length(q);
    if (r > 1.0) {                                                           // light that leaves the dome sideways grazes the plastic and fills the slope of the hole
        vec3 l = normalize(vec3(-q, 0.40));
        o.lit += o.color * LEDGREEN * m.room.y * 0.55 * max(dot(n, l), 0.0) / (r * r);
        if (r * LED < HOLE) { o.color *= 0.10; o.lit *= 0.10; o.rim = 0.0; o.lamps *= 0.1; }                             // the gap between lens and hole
        return;
    }
    float z = sqrt(max(1.0 - r * r, 0.0));
    vec3 dome = normalize(vec3(q, z + 0.12));
    // From inside: the dome is a magnifying glass over the chip. Toward its edge the way through the resin is longer, so it is darker and deeper green
    float chip = exp(-r * r * 9.0), cloud = 0.16 + 0.50 * z * z;
    vec3 inside = mix(vec3(0.07, 0.80, 0.012), LEDGREEN, z) * cloud + vec3(0.95, 1.55, 0.42) * chip;
    float collar = 1.0 - 0.45 * smoothstep(0.86, 1.0, r);                    // the foot of the dome sits in the shade of the hole
    // From outside: resin is green without any light in it, and its smooth top mirrors the lamp and the window
    o.color = vec3(0.035, 0.150, 0.030);
    float up = 0.5 - 0.5 * dome.y, edge = 0.04 + 0.50 * pow(1.0 - max(dot(dome, v), 0.0), 5.0);
    o.lit = inside * collar * m.room.y;
    o.lit += o.color * (keyLight() * max(dot(dome, KEY), 0.0) * 0.66 + skyLight() * max(dot(dome, SKY), 0.0) * 0.10 + 0.08 * bounced());
    o.lit += keyLight() * shine(dome, v, KEY, 0.24, 0.045) * 1.55 + skyLight() * shine(dome, v, SKY, 0.20, 0.045) * 0.60 + edge * bounced() * mix(0.10, 0.30, up);
    o.rim = 0.0;
}
Look cabinet(vec2 p) {
    const float E = 0.0011, RUBBER = 0.0055;                                  // RUBBER: how far the seal around the glass goes
    float d = glassEdge(tubeAt(p)), w = slopeWidth(glassZ(p)), h = height(p);
    vec2 g = vec2(height(p + vec2(E, 0)) - h, height(p + vec2(0, E)) - h) / E;
    vec2 away = normalize(vec2(glassEdge(tubeAt(p + vec2(E, 0))), glassEdge(tubeAt(p + vec2(0, E)))) - d + 1e-7);          // away from the glass

    float ao = openSky(p, h), sh = lampShadow(p, h), day = skyShadow(p, h), slope = smoothstep(w * 1.05, w * 0.9, d), button = 0.0;
    if (m.cab.w > 0.5) {
        Side s = sides(p);
        button = smoothstep(0.004, -0.004, s.button);
        float gap = 1.0 - 0.80 * max(smoothstep(0.0040, 0.0008, abs(s.button - 0.007)), smoothstep(0.0050, 0.0010, s.seam));
        ao *= gap; sh *= gap;                                                 // no light gets into the narrow gaps, whichever way they run
    }

    // The plastic. The mould was eaten by sparks, which leaves fine pits, and a large moulded front is never quite flat.
    // Hands and years have polished, scratched and yellowed it, and dirt collects where nobody wipes.
    float fine = noise(p * 250.0) + 0.5 * noise(p * 510.0 + 7.0), wide = noise(p * 2.1 + 4.0), worn = noise(p * 6.0 + 20.0);
    float cut = scratches(p) * m.plastic.z;
    vec2 pits = vec2(noise(p * 250.0 + 31.0) - noise(p * 250.0 + 131.0), noise(p * 250.0 + 77.0) - noise(p * 250.0 + 177.0));
    vec2 waves = vec2(noise(p * 5.0 + 50.0), noise(p * 5.0 + 90.0)) - 0.5;
    vec3 n = normalize(vec3(-g * (1.0 - 0.12 * cut) + pits * mix(0.085, 0.030, max(slope, button)) + waves * 0.030, 1.0));
    vec3 v = normalize(vec3(-p, m.tube.y));

    vec3 c = mix(vec3(0.660, 0.590, 0.480), vec3(0.640, 0.545, 0.400), smoothstep(0.35, 0.8, wide) * m.plastic.x) * (0.97 + 0.04 * fine);
    c *= 1.0 + 0.10 * cut;
    c = mix(c, vec3(0.30, 0.27, 0.22), m.wear.x * smoothstep(0.75, 0.25, ao) * (0.5 + worn));
    if (d < RUBBER) c = vec3(0.018);
    float rough = m.plastic.y + 0.13 * (fine - 0.75) - 0.13 * smoothstep(0.55, 0.85, worn) - 0.10 * slope - 0.18 * button + 0.10 * cut;
    rough = clamp(rough, 0.16, 0.9);
    vec2 dust = floor(p * 330.0);
    float speck = step(1.0 - m.plastic.w, hash(dust + 3.0)) * step(0.35, hash(dust + 8.0));
    c = mix(c, vec3(0.75, 0.73, 0.70), speck * 0.5);
    rough = mix(rough, 0.95, speck);

    Look o;
    o.color = c;
    float up = 0.5 - 0.5 * n.y;
    vec3 ambient = mix(vec3(0.050, 0.046, 0.044), vec3(0.105, 0.105, 0.115), up) * bounced();
    o.lit = c * (keyLight() * max(dot(n, KEY), 0.0) * sh * 0.66 + skyLight() * max(dot(n, SKY), 0.0) * ao * day * 0.10 + ambient * ao);
    o.lit += keyLight() * shine(n, v, KEY, rough, 0.045) * sh * 1.55 + skyLight() * shine(n, v, SKY, rough, 0.045) * ao * day * 0.45;

    // Light of the screen: a slope that looks at the glass is lit by it directly, the flat front only by what the room in front
    // sends back, more of it close to the glass
    o.rim = clamp(dot(n.xy, -away) * 1.15, 0.0, 1.0) * mix(0.35, 1.0, ao) * step(RUBBER, d);
    o.lamps = mix(vec2(0.034, 0.010), vec2(0.010, 0.034), smoothstep(-1.6, 1.6, p.x)).xyxy * (0.7 + 0.6 * exp(-max(d - w, 0.0) * 5.0)) * ao;
    powerLight(p, n, v, o);
    return o;
}
void main() {
    int n = int(m.qual.y);
    vec3 lit = vec3(0), color = vec3(0), eye = vec3(0, 0, m.tube.y);
    vec4 lamps = vec4(0);
    float rim = 0.0, cover = 0.0;
    for (int k = 0; k < n * n; k++) {
        vec2 p = fromMiddle(gl_FragCoord.xy - 0.5 + (vec2(k % n, k / n) + 0.5) / float(n));
        vec3 dir = normalize(vec3(p, 0) - eye);
        Look o;
        if (cabinetBox(p) > 0.0) o = behind(eye, dir);
        else if (glassEdge(tubeAt(p)) < 0.0) continue;
        else o = cabinet(p);
        lit += min(o.lit, vec3(8.0)); color += o.color; rim += o.rim; lamps += o.lamps; cover += 1.0;
    }
    if (cover < 0.5) { o0 = o1 = o2 = vec4(0); return; }
    float dither = (hash(gl_FragCoord.xy) - 0.5) / 255.0;                     // two of the pictures have 8 bits: no bands
    o0 = vec4(lit / cover, cover / float(n * n));
    o1 = vec4(sqrt(color / cover), rim / cover);
    o2 = clamp(sqrt(lamps / cover * 4.0) + dither, 0.0, 1.0);
}
