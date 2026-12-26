// the boot's leather: which piece is sewn onto which, the padding and the stitches. p is a place on the boot in meters, see src/boot.h
float bFade(float px, float size) { return clamp(1.6 - px / size * 2.2, 0.0, 1.0); }      // something this small is gone once a pixel is bigger
float bFold = 0.0;      // how much the boot is bent right now, 0 to 1: the creases get deeper
float mid(float z) { return -(z - 0.02) * 0.075; }
float gap(vec3 p) {      // distance to the gap under the laces
    if (p.z < 0.0 || p.y < 0.010) return 1.0; float x = p.x - mid(p.z), w = mix(0.0125, 0.0080, clamp((p.z - 0.02) / 0.070, 0.0, 1.0));
    return p.z < 0.090 ? abs(x) - w : length(vec2(x, p.z - 0.090)) - 0.0080;
}
const float STAY = 0.0125;                                                           // the strip with the eyelets is this wide
float quarter(vec3 p) { return (p.z - 0.094 + 0.60 * (0.045 - p.y)) * 0.857; }       // the side piece ends here, the toe piece starts
float counter(vec3 p) { return (p.z + 0.034 + 0.52 * (p.y + 0.018)) * 0.887; }       // the piece round the heel
float step2(float d) { return smoothstep(-0.0005, 0.0005, d); }
// the padded toe: distance to the nearest line sewn into it, and how far along that line
vec2 quilt(vec3 p) {
    float x = p.x - mid(p.z), z = p.z + 7.0 * x * x; vec2 r = vec2(1.0, 0.0);
    float a = abs(z - 0.122), b = abs(z - 0.137), c = abs(z - 0.152), l = z < 0.153 ? abs(abs(x) - 0.0130) : 1.0;
    float t = min(a, min(b, c)); r = t < l ? vec2(t, x) : vec2(l, p.z); return r;
}
bool onToe(vec3 p) { return quarter(p) > 0.0 && gap(p) > STAY && p.y > 0.0; }
float sewn(float d, float along, float px) { return (1.0 - smoothstep(0.00022, 0.00052, abs(d))) * smoothstep(0.10, 0.22, abs(fract(along / 0.0026) - 0.5) * -1.0 + 0.5) ; }
// every row of stitches that comes near p
float thread(vec3 p, float px) {
    float g = gap(p), q = quarter(p), c = counter(p), s = 0.0;
    if (g < STAY) s = max(sewn(g - STAY + 0.0018, p.z + p.x, px), sewn(g - 0.0016, p.z + p.x, px));
    else if (c < 0.0) s = max(sewn(c + 0.0018, p.y, px), sewn(c + 0.0040, p.y, px));
    else if (q < 0.0) s = max(sewn(q + 0.0018, p.y + p.x, px), sewn(q + 0.0040, p.y + p.x, px));
    else if (p.y > 0.0) { vec2 k = quilt(p); s = sewn(k.x, k.y, px); }
    return s;
}
float grain(vec3 p, float px) {
    vec2 q = vec2(p.x + p.y * 0.63, p.z - p.y * 0.41); float h = 0.0, f = bFade(px, 0.0012);
    if (f > 0.0) { float a = abs(vnoise(q * 1150.0) - 0.5) + abs(vnoise(q * 1150.0 * mat2(0.8, 0.6, -0.6, 0.8) * 1.4 + 9.0) - 0.5); h += min(a, 0.35) * 0.00010 * f; }
    return h + (fbm(q * 160.0) - 0.5) * 0.00022;
}
float relief(vec3 p, int part, float px) {
    float h = grain(p, px); if (part == 5) return h;
    float g = gap(p), q = quarter(p), c = counter(p);
    if (g < 0.0) return h * 0.4;                                                     // the tongue underneath
    float stay = 1.0 - step2(g - STAY); h += stay * 0.0011 + (1.0 - step2(c)) * 0.0009 * (1.0 - stay) + (1.0 - step2(q)) * 0.0008;
    if (onToe(p)) h += 0.0015 * (1.0 - exp(-quilt(p).x / 0.0022)) * smoothstep(0.0, 0.004, quarter(p)) * smoothstep(0.0, 0.012, p.y);
    float bend = exp(-pow((p.z - 0.082 - 0.35 * (p.y - 0.02)) / 0.016, 2.0)) * smoothstep(0.0, 0.010, g - STAY) * smoothstep(-0.012, 0.0, p.y); h += bend * (fbm(vec2(p.z * 420.0 + p.y * 160.0, p.y * 60.0)) - 0.5) * (0.0011 + 0.0022 * bFold);      // creases where the foot bends
    return h + thread(p, px) * 0.00030 * bFade(px, 0.0009);
}
// color, shine and dirt of every part
void paint(inout Surf s, vec3 p, vec3 uv, vec3 n, int part, float px) {
    const vec3 RED = lin(vec3(0.50, 0.085, 0.075)), THREAD = lin(vec3(0.62, 0.61, 0.58)); float f = bFade(px, 0.0011);
    if (part == 0) {
        float g = gap(p), c = counter(p), q = quarter(p); s.rough = 0.36 + 0.10 * (fbm(p.xz * 90.0 + p.y * 70.0) - 0.5);
        if (g < 0.0) { s.rough = 0.8; s.spec = 0.4; s.ao = 0.55; }
        else {
            if (c < 0.0 && g > STAY) s.alb = RED;
            float e = min(abs(g - STAY), g > STAY ? min(abs(c), c > 0.0 ? abs(q) : 1.0) : 1.0); s.ao *= mix(0.45, 1.0, smoothstep(0.0, 0.0013 + px, e));
            if (onToe(p)) s.ao *= mix(0.55, 1.0, smoothstep(0.0, 0.0022, quilt(p).x));
            s.alb = mix(s.alb, THREAD, thread(p, px) * mix(0.30, 1.0, f) * 0.8);
            for (int i = 0; i < 5; i++) { float z = 0.087 - 0.0115 * float(i), w = mix(0.0125, 0.0080, clamp((z - 0.02) / 0.070, 0.0, 1.0)) + 0.0062, d = length(vec2(abs(p.x - mid(z)) - w, p.z - z)); if (p.y > 0.010 && d < 0.0032) { float hole = 1.0 - smoothstep(0.0017, 0.0017 + px, d); s.alb = mix(vec3(0.10), vec3(0.002), hole); s.rough = 0.3; s.ao *= 1.0 - 0.8 * hole; } }
        }
        s.ao *= mix(0.45, 1.0, smoothstep(-0.0165, -0.0110, p.y - 0.009 * smoothstep(0.10, 0.18, p.z)));
    } else if (part == 1) {      // hard plastic, a line round the edge, small dimples underneath
        float y = p.y - 0.009 * smoothstep(0.10, 0.18, p.z); s.rough = 0.24; s.alb = mix(s.alb, RED, (1.0 - smoothstep(0.0009, 0.0009 + px, abs(y + 0.0215))) * step(-0.5, n.y));
        if (n.y < -0.7) { vec2 q = p.xz * mat2(0.707, 0.707, -0.707, 0.707) / 0.0050; float d = length(fract(q) - 0.5); s.ao *= 1.0 - 0.30 * (1.0 - smoothstep(0.20, 0.32, d)) * bFade(px, 0.004); float rib = abs(abs(p.x - mid(max(p.z, 0.0)) * 0.9) - 0.009); if (p.z > -0.03 && p.z < 0.055) { float k = 1.0 - smoothstep(0.0028, 0.0034, rib); s.alb = mix(s.alb, RED, k); } }
        s.ao *= mix(0.55, 1.0, smoothstep(-0.034, -0.018, y));
    } else if (part == 2) { s.alb = mix(lin(vec3(0.88, 0.88, 0.86)), s.alb, smoothstep(0.0028, 0.0028 + px, uv.x)); s.rough = 0.28; s.ao = mix(0.55, 0.8, smoothstep(0.0, 0.004, uv.x)); }
    else if (part == 3) {      // the lining, darker the deeper it is, and the insole
        float deep = smoothstep(-0.010, 0.056, p.y); s.rough = 0.9; s.spec = 0.25; s.ao = mix(0.16, 0.85, deep) * smoothstep(0.065, 0.0, p.z); s.alb *= 0.85 + 0.3 * mix(0.5, vnoise(vec2(p.x + p.y, p.z) * 1500.0), f); if (n.y > 0.7) s.alb = lin(vec3(0.27, 0.27, 0.28));
    } else if (part == 4) { s.rough = 0.85; s.spec = 0.35; s.alb *= mix(1.0, 0.75 + 0.5 * vnoise(vec2(p.x - p.z, p.y) * 1700.0), f); s.ao = 0.85; }
    else if (part == 5) {      // the tongue: one row of stitches inside its edge
        s.rough = 0.38; float d = uv.x - 0.0036; s.alb = mix(s.alb, THREAD, sewn(d, p.z + p.x, px) * mix(0.30, 1.0, f) * 0.8 * step(0.45, uv.z)); s.ao *= mix(0.6, 1.0, smoothstep(0.0, 0.0011, abs(d) + (uv.z < 0.45 ? 1.0 : 0.0))); if (n.y < -0.2) s.ao *= 0.35;
    } else { s.rough = 0.85; s.spec = 0.35; s.wrap = 0.2; vec2 w = vec2(uv.x + abs(uv.y) * 0.9, uv.y) / vec2(0.0011, 0.0014); s.alb *= mix(1.0, 0.72 + 0.38 * smoothstep(0.05, 0.35, 0.5 - abs(fract(w.x) - 0.5)), f); s.ao = 0.9; }
}
