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
    float s = 0.0; for (int k = 0; k < 2; k++) { vec2 q = p * (k == 0 ? 3.1 : 4.7) + float(k) * 17.0, i = floor(q), f = fract(q) - 0.5; float a = hash(i) * 6.28, l = 0.10 + 0.30 * hash(i + 5.0); if (hash(i + 9.0) > 0.42) continue;
        f -= (vec2(hash(i + 2.0), hash(i + 3.0)) - 0.5) * 0.4; vec2 d = vec2(cos(a), sin(a)); float u = dot(f, d), v = dot(f, vec2(-d.y, d.x)) + u * u * 0.3; s += smoothstep(0.0055, 0.0015, abs(v)) * smoothstep(l, l * 0.5, abs(u)); }
    return min(s, 1.0);
}
Look cabinet(vec2 p) {
    const float E = 0.0011; float d = glassEdge(tubeAt(p)), gz = glassZ(p), w = slopeWidth(gz), h = height(p); vec2 g = vec2(height(p + vec2(E, 0)) - h, height(p + vec2(0, E)) - h) / E;
    vec2 away = normalize(vec2(glassEdge(tubeAt(p + vec2(E, 0))), glassEdge(tubeAt(p + vec2(0, E)))) - d + 1e-7);          // away from the glass

    // ambient occlusion: how much of the sky over this place is hidden by the shape around it
    float hid = 0.0; for (int i = 0; i < 20; i++) { float a = float(i) * 2.39996, r = 0.006 + 0.085 * float(i) * float(i) / 400.0; hid += clamp((height(p + vec2(cos(a), sin(a)) * r) - h) / r, 0.0, 1.4); }
    float ao = clamp(1.0 - hid / 20.0 * 1.25, 0.05, 1.0), sh = shadow(p, h);
    if (m.cab.w > 0.5) sh *= mix(1.0, clamp(thingShadow(vec3(p, h + 0.01), KEY, 1.3, 6.0), 0.0, 1.0), step(0.25, p.y));

    // the plastic. The mould was eaten by sparks, which leaves fine pits; hands and years have polished, scratched and yellowed it
    float fine = noise(p * 250.0) + 0.5 * noise(p * 510.0 + 7.0), wide = noise(p * 2.1 + 4.0), worn = noise(p * 6.0 + 20.0), cut = scratches(p);
    vec2 pits = vec2(noise(p * 250.0 + 31.0) - noise(p * 250.0 + 131.0), noise(p * 250.0 + 77.0) - noise(p * 250.0 + 177.0));
    float slope = smoothstep(w * 1.05, w * 0.9, d), button = 0.0; if (m.cab.w > 0.5) { Side s = sides(p); button = smoothstep(0.004, -0.004, s.button); float gap = 1.0 - 0.80 * max(smoothstep(0.0040, 0.0008, abs(s.button - 0.007)), smoothstep(0.0050, 0.0010, s.seam)); ao *= gap; sh *= gap; }   // no light gets into the narrow gaps, whichever way they run
    vec2 sink = vec2(noise(p * 5.0 + 50.0), noise(p * 5.0 + 90.0)) - 0.5;                                                  // a large moulded front is never quite flat
    vec3 n = normalize(vec3(-g * (1.0 - 0.12 * cut) + pits * mix(0.085, 0.030, max(slope, button)) + sink * 0.030, 1.0)), v = normalize(vec3(-p, m.tube.y));
    vec3 c = mix(vec3(0.660, 0.590, 0.480), vec3(0.640, 0.545, 0.400), smoothstep(0.35, 0.8, wide) * 0.7) * (0.97 + 0.04 * fine);
    c *= 1.0 + 0.10 * cut; c = mix(c, vec3(0.30, 0.27, 0.22), 0.32 * smoothstep(0.75, 0.25, ao) * (0.5 + worn));            // dirt collects where nobody wipes
    if (d < 0.0055) c = vec3(0.018);                                                                                       // the rubber around the glass
    float rough = clamp(0.50 + 0.13 * (fine - 0.75) - 0.13 * smoothstep(0.55, 0.85, worn) - 0.10 * slope - 0.18 * button + 0.10 * cut, 0.16, 0.9);
    vec2 dust = floor(p * 330.0); float speck = step(0.9972, hash(dust + 3.0)) * step(0.35, hash(dust + 8.0)); c = mix(c, vec3(0.75, 0.73, 0.70), speck * 0.5); rough = mix(rough, 0.95, speck);

    Look o; o.color = c; float up = 0.5 - 0.5 * n.y;    o.lit = c * (KEYCOLOR * max(dot(n, KEY), 0.0) * sh * 0.66 + SKYCOLOR * max(dot(n, SKY), 0.0) * ao * 0.10 + mix(vec3(0.050, 0.046, 0.044), vec3(0.105, 0.105, 0.115), up) * ao) * m.lamp.w;
    o.lit += (KEYCOLOR * shine(n, v, KEY, rough, 0.045) * sh * 1.55 + SKYCOLOR * shine(n, v, SKY, rough, 0.045) * ao * 0.45) * m.lamp.w;
    o.rim = clamp(dot(n.xy, -away) * 1.15, 0.0, 1.0) * mix(0.35, 1.0, ao) * step(0.0055, d);                                // a slope that looks at the glass is lit by it, the flat front is not
    o.lamps = mix(vec2(0.034, 0.010), vec2(0.010, 0.034), smoothstep(-1.6, 1.6, p.x)).xyxy * (0.7 + 0.6 * exp(-max(d - w, 0.0) * 5.0)) * ao;   // what the room in front sends back, more of it close to the glass

    // the green light
    vec2 led = p - vec2(ASP * 0.90, 1.0 + m.arc.z + 0.040 + 0.006); float ld = box(led, vec2(0.022, 0.0060), 0.004);
    o.lit = mix(o.lit, vec3(0.06, 1.7, 0.20) * (0.55 + 0.6 * smoothstep(0.02, 0.0, abs(led.x))), smoothstep(0.0008, -0.0008, ld)); o.lit += vec3(0.0, 0.10, 0.012) * exp(-max(ld, 0.0) * 75.0);
    return o;
}
void main() {
    int n = int(m.qual.y); vec3 lit = vec3(0), color = vec3(0); float rim = 0.0, cover = 0.0; vec4 lamps = vec4(0); vec3 eye = vec3(0, 0, m.tube.y);
    for (int k = 0; k < n * n; k++) {
        vec2 p = fromMiddle(gl_FragCoord.xy - 0.5 + (vec2(k % n, k / n) + 0.5) / float(n)); vec3 dir = normalize(vec3(p, 0) - eye); Look o;
        if (!thing(eye, dir, o)) { if (cabinetBox(p) > 0.0) o = behind(eye, dir); else if (glassEdge(tubeAt(p)) < 0.0) continue; else o = cabinet(p); }
        lit += min(o.lit, vec3(8.0)); color += o.color; rim += o.rim; lamps += o.lamps; cover += 1.0;
    }
    if (cover < 0.5) { o0 = o1 = o2 = vec4(0); return; }
    float r = (hash(gl_FragCoord.xy) - 0.5) / 255.0;                         // two of the pictures have 8 bits: no bands
    o0 = vec4(lit / cover, cover / float(n * n)); o1 = vec4(sqrt(color / cover), rim / cover); o2 = clamp(sqrt(lamps / cover * 4.0) + r, 0.0, 1.0);
}
