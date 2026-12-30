// look.glsl - what a place on the piece looks like: material, how wet, how hot it has been, how smooth, and what is on it.
struct Surf {
    vec3 n, base;      // direction it faces, color of what is under the shine
    float rough, f0;   // of the outer skin
    vec3 metal;        // more than 0: a metal of that color
    vec3 mfp;          // how far light travels inside, mm; 0 for not at all
    float ice;         // 1: clear all the way through
    float sheen;       // a second skin: film of water, 0..1
};
vec3 veins(vec3 p, float s, out float v) { vec3 q = p / s, w = vec3(fbm(q * .7, 4), fbm(q * .7 + 17.0, 4), fbm(q * .7 + 41.0, 4)) - .5; q += w * 2.6; float a = abs(fbm(q * vec3(.55, 1.1, .55) + 3.0, 5) - .5) * 2.0, b = abs(fbm(q * vec3(1.7, 1.2, 1.7) + 11.0, 4) - .5) * 2.0; v = max(pow(max(0.0, 1.0 - a * 3.2), 3.0), .55 * pow(max(0.0, 1.0 - b * 5.0), 3.0)); return w; }
vec3 body(uint m, vec3 p, float wet, float heat, out float rough, out vec2 grain, out vec3 mfp) {
    vec3 c; rough = .9; grain = vec2(.05, .4); mfp = vec3(0); float v; vec3 id; // grain: how bumpy, and how large the grains are (mm)
    const float red = U.kiln.x;
    if (m == M_TERRA) { c = heat < 550.0 ? mix(vec3(.5, .29, .19), vec3(.235, .105, .062), smoothstep(.05, .5, wet)) : mix(mix(vec3(.62, .27, .14), vec3(.5, .19, .1), smoothstep(900.0, 1080.0, heat)), vec3(.19, .085, .06), smoothstep(1100.0, 1230.0, heat)); if (heat > 550.0) c = mix(c, vec3(.075, .065, .06), red * .75); c *= .9 + .2 * fbm(p / 4.0, 4); }
    else if (m == M_STONEW) { c = heat < 550.0 ? mix(vec3(.5, .46, .4), vec3(.235, .205, .17), smoothstep(.05, .5, wet)) : mix(vec3(.72, .55, .42), mix(vec3(.6, .48, .34), vec3(.34, .27, .2), red), smoothstep(1050.0, 1230.0, heat)); vec3 k = cells(p / 1.7, id); if (id.x > .8) c = mix(c, id.y > .5 ? c * .45 : c * 1.3, smoothstep(.34, .2, k.x)); if (heat > 1180.0 && id.z > .9) c = mix(c, vec3(.05, .025, .015), smoothstep(.3, .16, k.x)); grain = vec2(.09, .55); }
    else if (m == M_PORC) { c = heat < 550.0 ? mix(vec3(.82, .8, .76), vec3(.56, .54, .5), smoothstep(.05, .5, wet)) : mix(vec3(.88, .84, .8), vec3(.88, .885, .875), smoothstep(1100.0, 1250.0, heat)); grain = vec2(.02, .3); if (heat > 1150.0) mfp = vec3(1.2, 1.0, .8) * smoothstep(1150.0, 1280.0, heat); }
    else if (m == M_BLACK) { c = heat < 550.0 ? mix(vec3(.16, .13, .115), vec3(.05, .042, .038), smoothstep(.05, .5, wet)) : vec3(.026, .023, .021); }
    else if (m == M_PLASTI) { c = vec3(.4, .35, .27); rough = .55; grain = vec2(.015, .5); }
    else if (m == M_WAX) { c = vec3(.86, .66, .33); rough = .4; grain = vec2(.01, 1.0); mfp = vec3(5.0, 3.0, 1.2); }
    else if (m == M_CARRARA) { veins(p, 62.0, v); c = mix(vec3(.9, .895, .88), vec3(.4, .42, .45), v * .75); c *= .93 + .1 * fbm(p / 30.0 + 4.0, 4); mfp = vec3(3.4, 3.0, 2.5) * (1.0 - .6 * v); grain = vec2(.05, .5); rough = .75; }
    else if (m == M_NERO) { veins(p + 200.0, 48.0, v); v = smoothstep(.25, .9, v); c = mix(vec3(.017, .016, .017), vec3(.82, .76, .66), v * .85); grain = vec2(.04, .4); rough = .7; }
    else if (m == M_ALAB) { veins(p + 90.0, 70.0, v); c = mix(vec3(.92, .84, .74), vec3(.66, .42, .24), v * .55 + .25 * smoothstep(.5, .8, fbm(p / 50.0, 4))); mfp = vec3(9.0, 6.5, 4.2); grain = vec2(.03, .5); rough = .6; }
    else if (m == M_SOAP) { veins(p + 50.0, 40.0, v); c = mix(vec3(.2, .25, .21), vec3(.47, .52, .45), v) * (.75 + .5 * fbm(p / 7.0, 4)); grain = vec2(.02, .5); rough = .6; }
    else if (m == M_LIME) { c = vec3(.74, .67, .54) * (.82 + .3 * fbm(p / 14.0, 5)); vec3 k = cells(p / 3.6, id); if (id.x > .84) c = mix(c, vec3(.86, .81, .7), smoothstep(.35, .3, k.x) * smoothstep(.1, .22, k.x)); grain = vec2(.11, .45); }
    else if (m == M_SANDST) { vec3 w = p + (vec3(fbm(p / 60.0, 4), fbm(p / 55.0 + 9.0, 4), fbm(p / 60.0 + 21.0, 4)) - .5) * vec3(30.0, 26.0, 30.0); float y = w.y + w.x * .07; float a = vnoise(vec3(1.5, y * .11, 2.0)), b = vnoise(vec3(4.0, y * .5, 7.0)), f = vnoise(vec3(9.0, y * 1.7, 3.0)); c = mix(vec3(.75, .52, .32), vec3(.55, .25, .14), smoothstep(.45, .75, a)); c = mix(c, vec3(.85, .7, .5), smoothstep(.55, .8, b) * .7); c *= .8 + .3 * f; grain = vec2(.26, .42); id = hash3(ivec3(floor(p / .42))); c *= .84 + .32 * id.x; }
    else if (m == M_GRANITE) { vec3 k = cells(p / 2.6 + (fbm(p, 3) - .5) * .5, id); c = id.x < .42 ? vec3(.66, .62, .58) : id.x < .68 ? vec3(.62, .43, .36) : id.x < .86 ? vec3(.5, .5, .5) : vec3(.04, .038, .036); c *= .75 + .4 * id.y; grain = vec2(.08, .8); rough = .7; if (id.x >= .86) rough = .25; }
    else if (m == M_BRICK) { ivec3 bi; brickwork(p, bi); vec3 h = hash3(bi); c = mix(vec3(.5, .17, .095), vec3(.36, .12, .085), h.x); c = mix(c, vec3(.58, .3, .17), h.y * h.y * .7); c *= .72 + .55 * fbm(p / 5.0, 5); vec3 k = cells(p / 2.4, id); if (id.y > .82) c = mix(c, id.z > .6 ? vec3(.7, .55, .42) : vec3(.12, .06, .05), smoothstep(.32, .18, k.x)); grain = vec2(.17, .6); }
    else if (m == M_MORTAR) { c = vec3(.58, .55, .49) * (.7 + .5 * fbm(p / 2.0, 4)); id = hash3(ivec3(floor(p / .7))); c *= .85 + .3 * id.x; grain = vec2(.25, .6); }
    else if (m == M_PLASTER) { c = vec3(.87, .86, .83); grain = vec2(.02, .5); }
    else if (m == M_ICE) { c = vec3(.95, .98, 1.0); rough = .3; grain = vec2(.03, 3.0); }
    else if (m == M_SNOW) { c = vec3(.93, .95, .97); mfp = vec3(3.0, 3.6, 4.4); grain = vec2(.3, .6); }
    else { id = hash3(ivec3(floor(p / .45))); c = mix(vec3(.6, .41, .24), vec3(.74, .55, .35), id.x); if (id.y > .97) c = vec3(.24, .16, .11); else if (id.y > .93) c = vec3(.82, .74, .62); c *= .8 + .35 * vnoise(p / 1.1); grain = vec2(.42, .45); }
    if (!isClay(m) && m != M_ICE && m != M_SNOW && m != M_PLASTI && m != M_WAX) { float s = m == M_CARRARA || m == M_NERO || m == M_GRANITE || m == M_ALAB ? .85 : .55; c *= mix(1.0, s, smoothstep(.05, .6, wet)); }
    return c;
}
Surf lookAt(vec3 p, vec3 n, vec3 r) { // r picks one of the cells around the place; over many samples that blends them
    Surf s; vec3 g = toCell(p); ivec3 v = ivec3(floor(g - .5 + r)); if (airAt(v)) v = ivec3(floor(g - n * .8)); Att a = attAt(v); uint m = matOf(a.b), kd = kindOf(a.b); float wet = moistOf(a.b), heat = heatOf(a.b), fin = finishOf(a.b); m = realMat(m, p);
    vec2 gr; s.base = body(m, p, wet, heat, s.rough, gr, s.mfp); s.f0 = .04; s.metal = vec3(0); s.ice = 0.0; s.sheen = isClay(m) && heat < 500.0 ? smoothstep(.62, .95, wet) * .8 : m == M_SAND ? 0.0 : m == M_ICE || m == M_SNOW ? 0.0 : smoothstep(.6, 1.0, wet); s.n = n;
    float pol = smoothstep(.3, .98, fin); s.rough = mix(s.rough, .045, pol); if (isClay(m)) s.rough = mix(.92, .42, fin); float bumpy = gr.x * (1.0 - pol) * (1.0 - .6 * fin);
    if (!isClay(m) && m != M_ICE && m != M_WAX && m != M_PLASTI) s.base = mix(s.base, mix(vec3(dot(s.base, vec3(.33))), vec3(.8), .55), (1.0 - smoothstep(.0, .55, fin)) * (m == M_NERO || m == M_SOAP || m == M_GRANITE ? .32 : m == M_CARRARA || m == M_ALAB ? .12 : .06)); // broken stone is dusty and pale, polish brings the color out
    if (m == M_ICE) { s.ice = 1.0; s.rough = mix(.55, .015, smoothstep(.0, .85, max(fin, wet * .9))); }
    float ti = 0.0;
    if (a.c != 0u) { float op = pigOp(a.c); vec3 pc_ = pigCol(a.c); bool fired_ = pigFired(a.c); s.base = mix(s.base, pc_, op); s.mfp *= 1.0 - op; if (!fired_) { s.rough = mix(s.rough, .5, op * .8); bumpy *= 1.0 - .6 * op; } if (s.ice > 0.0 && r.x < op) { s.ice = 0.0; } }
    if (kd == C_GLAZE) {
        float t = topThick(a.a) / 255.0, me = float(a.a >> 8 & 255u) / 255.0; uint i1 = min(a.a & 255u, 12u), i2 = min(a.a >> 16 & 255u, 12u); if (i2 != i1 && r.y > smoothstep(-.35, .75, t * 1.1 - fbm(p * vec3(.4, .09, .4), 3) * .9 - .1)) i1 = i2; /* two glazes melt into each other, in streaks */
        vec3 raw = GLAZE_RAW[i1] * (.92 + .1 * vnoise(p * 3.0)); float cover = GLAZE_COVER[i1], thin = 1.0 - smoothstep(.12, .46, t); vec3 opq = GLAZE_OPQ[i1]; if (i1 == 4u) opq = mix(vec3(.3, .42, .34), opq, smoothstep(.2, .8, U.kiln.x)); vec3 ab = i1 == 4u ? mix(vec3(1.4, .5, .9), GLAZE_ABS[4], smoothstep(.2, .8, U.kiln.x)) : i1 == 1u ? mix(vec3(.35, .5, 1.6), GLAZE_ABS[1], smoothstep(.1, .7, U.kiln.x)) : GLAZE_ABS[i1];
        vec3 mel = s.base * exp(-ab * t * 2.2); mel = mix(mel, opq, 1.0 - exp(-t * 6.0 * cover / max(.05, 1.0 - cover * .8))); mel = mix(mel, mel * mix(vec3(1), GLAZE_THIN[i1], .5) + GLAZE_THIN[i1] * .25 * (i1 == 2u || i1 == 5u || i1 == 6u || i1 == 8u || i1 == 12u ? 1.0 : 0.0), thin); if (i1 == 5u || i1 == 11u) mel *= .97 + .05 * fbm(p / 3.0, 3);
        if (U.kiln.y > .02 && me > .7) { vec3 id; vec3 w = (vec3(vnoise(p * .3), vnoise(p * .3 + 9.0), vnoise(p * .3 + 19.0)) - .5) * 3.0; float c1 = cells((p + w) / 9.0, id).z * 9.0, c2 = cells((p + w) / 4.0 + 7.0, id).z * 4.0; float l = max(smoothstep(.16, .04, c1), .6 * smoothstep(.1, .03, c2)); mel *= 1.0 - U.kiln.y * l * .75; }
        float cov = smoothstep(0.0, .06, t); s.base = mix(s.base, mix(raw, mel, me), cov); s.rough = mix(s.rough, mix(.95, GLAZE_ROUGH[i1], smoothstep(.35, .95, me)), cov); s.f0 = mix(.04, .05, me); bumpy *= 1.0 - me * cov; s.mfp *= 1.0 - .7 * cov * cover; s.sheen = 0.0;
    } else if (kd == C_VARNISH) { float gl = float(a.a & 255u) / 255.0, t = topThick(a.a) / 255.0; s.rough = mix(s.rough, mix(.55, .05, gl), t); s.base *= mix(vec3(1), pow(max(s.base, .02), vec3(.18)) * vec3(1, .97, .92), t * gl * .8); bumpy *= 1.0 - t * .8; }
    else if (kd == C_LEAF) { uint i = a.a & 255u; float cr_ = fbm(p / 1.6, 4); s.metal = i == 0u ? vec3(1.0, .72, .3) : i == 1u ? vec3(.95, .93, .88) : i == 2u ? vec3(.95, .55, .38) : vec3(.62, .4, .22); s.rough = mix(.38, .09, fin) + cr_ * .14; bumpy = .02 + .1 * cr_ * (1.0 - fin); gr.y = 1.2; }
    if (bumpy > .001) {
        vec3 q = p / gr.y; float h = vnoise(q), e = .35; vec3 d = vec3(vnoise(q + vec3(e, 0, 0)) - h, vnoise(q + vec3(0, e, 0)) - h, vnoise(q + vec3(0, 0, e)) - h) / e; vec3 q2 = p / (gr.y * 3.7); h = vnoise(q2); d += vec3(vnoise(q2 + vec3(e, 0, 0)) - h, vnoise(q2 + vec3(0, e, 0)) - h, vnoise(q2 + vec3(0, 0, e)) - h) / e * .7; d -= n * dot(n, d); s.n = normalize(n - d * bumpy * 1.7);
        if (m == M_SAND || m == M_SANDST || m == M_GRANITE || m == M_SNOW || m == M_CARRARA) { vec3 h3 = hash3(ivec3(floor(p / (gr.y * 1.1)))); if (h3.z > .965 && a.c == 0u && kd == C_NONE) { s.n = normalize(n + (hash3(ivec3(floor(p / (gr.y * 1.1))) + 99) - .5) * 1.1); s.rough = .22; s.f0 = .09; } } }
    return s;
}
