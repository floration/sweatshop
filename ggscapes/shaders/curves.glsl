// How bright light becomes a picture. Linear light in (Rec. 709), linear display light from 0 to 1 out. The names are in CURVES, src/looks.h.
// 11 follows the reference code Polyphony Digital published for Gran Turismo 7 (gt7_tone_mapping.cpp, Copyright (c) 2025 Polyphony Digital Inc., MIT license).
vec3 hableA(vec3 x) { return (x*(0.15*x + 0.05) + 0.004)/(x*(0.15*x + 0.50) + 0.06) - 0.02/0.30; }

float hableSeg(float x, float lnA, float B) { return x > 0.0 ? exp(lnA + B*log(x)) : 0.0; }
float hableB(float x) { // John Hable, 2017: a toe, a straight piece and a shoulder
    const float toeS = 0.45, toeL = 0.22, shS = 2.0, shL = 0.60, shA = 0.40;
    float x0 = toeL*0.5, y0 = (1.0 - toeS)*x0, rest = 1.0 - y0, off = (1.0 - shL)*rest, x1 = x0 + off, y1 = y0 + off;
    float W = x0 + rest + exp2(shS) - 1.0, ox = 2.0*shA*shS, oy = 0.5*shA*shS;
    x0 /= W;
    x1 /= W;
    float m = (y1 - y0)/(x1 - x0), b = y0 - x0*m;
    float tB = m*x0/y0, tA = log(y0) - tB*log(x0), sx = 1.0 + ox - x1, sy = 1.0 + oy - y1, sB = m*sx/sy, sA = log(sy) - sB*log(sx);
    float top = 1.0 + oy - hableSeg(ox, sA, sB);
    x /= W;
    return (x < x0 ? hableSeg(x, tA, tB) : x < x1 ? m*x + b : 1.0 + oy - hableSeg(1.0 + ox - x, sA, sB))/top;
}

vec3 agx(vec3 c, int look) {
    c = mat3(0.842479062253094,0.0423282422610123,0.0423756549057051, 0.0784335999999992,0.878468636469772,0.0784336, 0.0792237451477643,0.0791661274605434,0.879142973793104)*c;
    c = clamp((log2(max(c, vec3(1e-10))) + 12.47393)/16.5, 0.0, 1.0);
    vec3 x2 = c*c, x4 = x2*x2;
    c = 15.5*x4*x2 - 40.14*x4*c + 31.96*x4 - 6.868*x2*c + 0.4298*x2 + 0.1191*c - 0.00232;
    if (look > 0) {
        c = pow(max(c*(look == 1 ? vec3(1) : vec3(1.0,0.9,0.5)), vec3(0)), vec3(look == 1 ? 1.35 : 0.8));
        float l = dot(c, vec3(0.2126,0.7152,0.0722));
        c = l + (look == 1 ? 1.4 : 0.8)*(c - l);
    }
    c = mat3(1.19687900512017,-0.0528968517574562,-0.0529716355144438, -0.0980208811401368,1.15190312990417,-0.0980434501171241, -0.0990297440797205,-0.0989611768448433,1.15107367264116)*c;
    return pow(max(c, vec3(0)), vec3(2.2));
}

float uchimura(float x) {
    const float P = 1.0, a = 1.0, m = 0.22, l = 0.4, c = 1.33;
    float l0 = (P - m)*l/a, S0 = m + l0, S1 = m + a*l0, C2 = a*P/(P - S1);
    float w0 = 1.0 - smoothstep(0.0, m, x), w2 = step(m + l0, x), w1 = 1.0 - w0 - w2;
    return m*pow(max(x, 0.0)/m, c)*w0 + (m + a*(x - m))*w1 + (P - (P - S1)*exp(-C2*(x - S0)/P))*w2;
}

vec3 lottes(vec3 x) {
    const float a = 1.6, d = 0.977, hi = 8.0, mi = 0.18, mo = 0.267, k = a*d;
    float below = (pow(hi, k) - pow(mi, k))*mo;
    float b = (-pow(mi, a) + pow(hi, a)*mo)/below, c = (pow(hi, k)*pow(mi, a) - pow(hi, a)*pow(mi, k)*mo)/below;
    x = min(x, vec3(hi));
    return pow(x, vec3(a))/(pow(x, vec3(k))*b + c);
}

vec3 pqOf(vec3 v) { vec3 y = pow(max(v, vec3(0))/100.0, vec3(0.1593017578125)); return pow((0.8359375 + 18.8515625*y)/(1.0 + 18.6875*y), vec3(78.84375)); }
vec3 ofPq(vec3 n) { vec3 p = pow(clamp(n, 0.0, 1.0), vec3(1.0/78.84375)); return pow(max(p - 0.8359375, vec3(0))/(18.8515625 - 18.6875*p), vec3(1.0/0.1593017578125))*100.0; }
vec3 toIct(vec3 c) {
    vec3 q = pqOf(vec3(dot(c, vec3(1688,2146,262)), dot(c, vec3(683,2951,462)), dot(c, vec3(99,309,3688)))/4096.0);
    return vec3(0.5*q.x + 0.5*q.y, dot(q, vec3(6610,-13613,7003))/4096.0, dot(q, vec3(17933,-17390,-543))/4096.0);
}
vec3 ofIct(vec3 i) {
    vec3 q = ofPq(vec3(i.x + 0.00860904*i.y + 0.11103*i.z, i.x - 0.00860904*i.y - 0.11103*i.z, i.x + 0.560031*i.y - 0.320627*i.z));
    return max(vec3(dot(q, vec3(3.43661,-2.50645,0.0698454)), dot(q, vec3(-0.79133,1.9836,-0.192271)), dot(q, vec3(-0.0259499,-0.0989137,1.12486))), vec3(0));
}
float gt7One(float x) {
    const float P = 2.5, mid = 0.538, lin = 0.444, k = (lin - 1.0)/(0.25 - 1.0);
    if (x >= lin*P) return P*lin + P*k - P*k*exp(lin/k - x/(k*P));
    float w = smoothstep(0.0, mid, x);
    return (1.0 - w)*mid*pow(max(x, 0.0)/mid, 1.280) + w*x;
}
vec3 gt7(vec3 c) { // each color by itself, and mixed with one that keeps its hue and pales where it gets too bright
    c = mat3(0.627404,0.069097,0.016391, 0.329283,0.919540,0.088013, 0.043313,0.011362,0.895595)*c;
    vec3 a = toIct(c), s = vec3(gt7One(c.r), gt7One(c.g), gt7One(c.b));
    float pale = 1.0 - smoothstep(0.98, 1.16, a.x/toIct(vec3(2.5)).x);
    s = min(mix(s, ofIct(vec3(toIct(s).x, a.yz*pale)), 0.6), vec3(2.5))/2.5;
    return max(mat3(1.660491,-0.124550,-0.018151, -0.587641,1.132900,-0.100579, -0.072850,-0.008349,1.118730)*s, vec3(0));
}

vec3 neutral(vec3 c) { // Khronos PBR neutral
    const float start = 0.76, de = 0.15;
    float x = min(c.r, min(c.g, c.b)), off = x < 0.08 ? x - 6.25*x*x : 0.04;
    c -= off;
    float peak = max(c.r, max(c.g, c.b));
    if (peak < start) return c;
    const float d = 1.0 - start;
    float now = 1.0 - d*d/(peak + d - start);
    c *= now/peak;
    return mix(c, vec3(now), 1.0 - 1.0/(de*(peak - now) + 1.0));
}

vec3 curve(vec3 c, int k) {
    c = max(c, vec3(0));
    float L = max(dot(c, vec3(0.2126,0.7152,0.0722)), 1e-6);
    vec3 o = c;
    if (k == 1) {                      // ACES, fitted by Stephen Hill
        c = vec3(dot(c, vec3(0.59719,0.35458,0.04823)), dot(c, vec3(0.07600,0.90834,0.01566)), dot(c, vec3(0.02840,0.13383,0.83777)));
        c = (c*(c + 0.0245786) - 0.000090537)/(c*(0.983729*c + 0.4329510) + 0.238081);
        o = vec3(dot(c, vec3(1.60475,-0.53108,-0.07367)), dot(c, vec3(-0.10208,1.10813,-0.00605)), dot(c, vec3(-0.00327,-0.07276,1.07602)));
    } else if (k == 2) o = c*(2.51*c + 0.03)/(c*(2.43*c + 0.59) + 0.14); // Krzysztof Narkowicz
    else if (k >= 3 && k <= 5) o = agx(c, k - 3);
    else if (k == 6) o = hableA(c*2.0)/hableA(vec3(11.2));
    else if (k == 7) o = vec3(hableB(c.r), hableB(c.g), hableB(c.b));
    else if (k == 8) { c = max(c - 0.004, vec3(0)); o = pow(c*(6.2*c + 0.5)/(c*(6.2*c + 1.7) + 0.06), vec3(2.2)); }
    else if (k == 9) {
        vec4 h = vec4(c, 6.0), a = 1.425*h + 0.05, f = (h*a + 0.004)/(h*(a + 0.55) + 0.0491) - 0.0821;
        o = f.rgb/f.w;
    } else if (k == 10) o = vec3(uchimura(c.r), uchimura(c.g), uchimura(c.b));
    else if (k == 11) o = gt7(c);
    else if (k == 12) o = lottes(c);
    else if (k == 13) o = c/(1.0 + L);
    else if (k == 14) o = c*(1.0 + L/16.0)/(1.0 + L);
    else if (k == 15) { vec3 t = c/(1.0 + c); o = mix(c/(1.0 + L), t, t); }
    else if (k == 16) o = neutral(c);
    else if (k == 17) o = c/L*log(L + 1.0)/log(2.0 + 8.0*pow(min(L/12.0, 1.0), 0.2345))/(log(13.0)/log(10.0));
    else if (k == 18) o = pow(c/(c + 0.155)*1.019, vec3(2.2));
    else if (k == 19) o = 1.0 - exp(-c);
    return clamp(o, 0.0, 1.0);
}
