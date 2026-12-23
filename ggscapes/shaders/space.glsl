// What shines far behind everything: a nebula, the galaxy we are in, and shooting stars. Included by common.glsl.
// v.wx[3]: nebula, its color, shooting stars, galaxy
vec3 hueOf(float h) { return clamp(abs(fract(h + vec3(0.0,2.0/3.0,1.0/3.0))*6.0 - 3.0) - 1.0, 0.0, 1.0); }
vec3 galaxy(vec3 d, float px) {
    const vec3 N = vec3(0.7422,0.6186,0.2577), C = vec3(-0.0310,0.4165,-0.9086);   // the pole of its disk, and where its middle is
    float n1 = fbm3(d*3.1 + 20.0, px*3.1), n2 = fbm3(d*8.3 + 40.0, px*8.3), n3 = fbm3(d*21.0 + 3.0, px*21.0), b = dot(d,N) + (n1 - 0.5)*0.14, l = dot(d,C);
    float mid = exp(-(1.0 - l)*7.5), wide = mix(0.085, 0.21, smoothstep(0.35, 1.0, l)), band = exp(-b*b/(wide*wide));
    float dust = smoothstep(0.40, 0.62, n2*0.6 + n1*0.4 + 0.10*(n3 - 0.5))*exp(-b*b/(0.0048 + 0.0042*mid));
    vec3 c = mix(vec3(0.30,0.38,0.62), vec3(1.0,0.78,0.52), clamp(mid*1.3, 0.0, 1.0))*band*(0.22 + 0.55*n2 + 0.95*mid)*(0.72 + 0.5*n3);
    c += vec3(0.75,0.20,0.32)*band*smoothstep(0.60, 0.74, n1*0.4 + n3*0.6)*0.35;                                 // clouds of hydrogen
    c *= 1.0 - 0.88*dust*vec3(0.86,0.95,1.0);
    vec3 q = floor(d*430.0);
    float s = hash(ivec3(q) + 900);
    return c + mix(vec3(0.7,0.8,1.0), vec3(1.0,0.86,0.68), hash(ivec3(q) + 31))*step(1.0 - 0.035*band*(1.0 - 0.7*dust), s)*(0.25 + 0.6*hash(ivec3(q) + 77));
}
vec3 nebula(vec3 d, float hue, float px) {
    vec3 p = d*1.55 + vec3(7.0,3.0,11.0), w = vec3(fbm3(p*1.3, px*2.0), fbm3(p*1.3 + 9.2, px*2.0), fbm3(p*1.3 + 17.7, px*2.0)) - 0.5;
    float f = fbm3(p + w*2.6, px*4.0), g = fbm3(p*1.7 + w*3.4 + 31.0, px*7.0), h = fbm3(p*4.1 + w*5.0 + 5.0, px*14.0);
    float a = smoothstep(0.40, 0.72, f + 0.16*(h - 0.5)), b = smoothstep(0.42, 0.74, g + 0.20*(h - 0.5)), edge = pow(1.0 - abs(2.0*f - 1.0), 14.0)*smoothstep(0.36, 0.58, g);
    float dark = smoothstep(0.50, 0.66, fbm3(p*2.3 - w*4.2 + 61.0, px*9.0));
    vec3 A = mix(vec3(0.55), hueOf(hue), 0.80), B = mix(vec3(0.50), hueOf(hue + 0.58), 0.75);
    vec3 c = A*a*(0.35 + 0.75*a) + B*b*b*0.70 + mix(A, vec3(1.0,0.94,0.86), 0.7)*(edge*0.34 + pow(a*b, 2.0)*0.75);
    return c*(1.0 - 0.80*dark)*(0.62 + 0.76*h);
}
vec3 shooting(vec3 d, float much, float px) { // they all come out of one spot, as in August
    const vec3 R = vec3(0.3015,0.9045,-0.3015);
    vec3 sum = vec3(0);
    for (int i = 0; i < 9; i++) {
        if (float(i) > much*8.0 + 0.5) break;
        float T = i == 0 ? 2.5 : 2.1 + 0.37*float(i), x = v.cam.w/T + (i == 0 ? 0.14 : float(i)*0.381), slot = floor(x), u = (x - slot)*T/0.95;
        if (u > 1.0) continue;
        int k = int(slot);
        vec3 h = vec3(hash(ivec3(k,i,501)), hash(ivec3(k,i,502)), hash(ivec3(k,i,503)));
        float az = 2.0*PI*h.x, el = mix(0.18, 1.05, h.y);
        vec3 P = i == 0 && (k == 8 || k == 12) ? normalize(vec3(-0.20,0.42,-0.86)) : vec3(sin(az)*cos(el), sin(el), -cos(az)*cos(el)); // those are there for the pictures on the cards
        if (dot(d,P) < 0.6) continue;
        vec3 t = normalize(P*dot(R,P) - R);
        float along = atan(dot(d,t), dot(d,P)), across = abs(dot(d, cross(P,t))), head = u*mix(0.30, 0.62, h.z), back = head - along;
        if (back < -px*2.0 || back > 0.34) continue;
        float tail = 1.0 - back/0.34, w = px*mix(0.5, 1.5, tail) + 0.0010*tail;
        sum += mix(vec3(0.45,0.75,1.0), vec3(1.0,0.96,0.86), tail*tail)*exp(-across*across/(w*w))*pow(tail, 2.4)*sin(PI*clamp(u, 0.0, 1.0))*(0.5 + 0.7*h.z);
    }
    return sum;
}
vec3 cosmos(vec3 d) {
    vec4 w = v.wx[3];
    float high = v.misc.w > 0.5 ? 1.0 : smoothstep(-0.02, 0.20, d.y);
    if (w.x + w.z + w.w <= 0.0 || high <= 0.0) return vec3(0);
    high *= 1.0 - smoothstep(0.12, 0.50, dot(air(vec3(0,1,0)), vec3(0.30,0.59,0.11)));      // not by day
    if (high <= 0.0) return vec3(0);
    vec3 c = vec3(0);
    if (w.w > 0.0) c += galaxy(d, v.misc.y)*w.w;
    if (w.x > 0.0) c += nebula(d, w.y, v.misc.y)*w.x;
    c = 1.0 - exp(-c*1.15);
    if (w.z > 0.0) c += shooting(d, w.z, v.misc.y);
    return c*high;
}
