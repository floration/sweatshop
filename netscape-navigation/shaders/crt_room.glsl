// What is behind and under the television: a wall and a desk. Nothing else stands there.
const float WALL = -1.15, DESK = 1.115;

struct Look { vec3 lit, color; float rim; vec4 lamps; };                     // light of the room on it; its own color; how much of the bezel light and of the four lamps it takes

vec3 woodColor(vec3 q) {
    float g = noise(vec2(q.x * 3.0, q.z * 46.0)) * 0.6 + noise(vec2(q.x * 11.0, q.z * 190.0)) * 0.4;
    return mix(vec3(0.20, 0.095, 0.042), vec3(0.34, 0.175, 0.080), g);
}
vec3 wallpaperColor(vec3 q) {
    float s = smoothstep(0.42, 0.46, abs(fract(q.x * 5.0) - 0.5));
    return mix(vec3(0.30, 0.33, 0.29), vec3(0.37, 0.39, 0.33), s) * (0.93 + 0.10 * noise(q.xy * 90.0));
}
Look behind(vec3 eye, vec3 dir) {
    float tw = (WALL - eye.z) / dir.z, td = dir.y > 0.0 ? (DESK - eye.y) / dir.y : 1e3;
    bool desk = td < tw;
    vec3 q = eye + dir * min(tw, td);
    Look o;
    o.color = desk ? woodColor(q) : wallpaperColor(q);

    // dark where the cabinet and the wall keep the light away
    float out_ = q.x - m.cab.x, beside = max(abs(q.x) - m.cab.x, 0.0);
    float open = 1.0 - 0.45 * exp(-beside * 7.0) - 0.30 * exp(-(desk ? q.z - WALL : DESK - q.y) * 9.0), near = 1.0;
    if (desk && q.z > FACE) {                                                // the desk in front of the cabinet: dark where they touch, and close to the screen
        near = 1.0 + 2.0 * exp(-(q.z - FACE) * 1.5);
        open *= 1.0 - 0.75 * exp(-(q.z - FACE) * 5.0) * smoothstep(0.10, -0.05, abs(q.x) - m.cab.x);
    }
    vec2 toLamp = q.xy - vec2(-1.6, -0.9), toWindow = q.xy - vec2(1.9, -0.7);
    float day = mix(1.0, 0.55 + 0.75 * exp(-dot(toWindow, toWindow) * 0.16), m.sky.w);                       // brighter near the window
    float fall = exp(-dot(toLamp, toLamp) * 0.22), side = 1.0 - 0.6 * smoothstep(0.0, 0.35, out_) * smoothstep(0.55, 0.15, out_);
    o.lit = o.color * (keyLight() * 0.26 * fall * side + skyLight() * 0.030 * day) * open;
    o.rim = 0.0;
    o.lamps = (q.x < 0.0 ? vec2(0.034, 0.022) : vec2(0.022, 0.034)).xyxy * open * near;                      // the screen lights the room in front of it, and the room lights the wall
    return o;
}
