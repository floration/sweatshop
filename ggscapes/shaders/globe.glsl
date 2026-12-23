// globe.glsl - the surface of the Earth from the maps in src/earth.h. Its shape and its numbers come from src/growearth.h. Included by mesh.frag.
struct Inst { vec4 r0, r1, r2, tint, misc; };
layout(std430,set=0,binding=1) readonly buffer Insts { Inst I[]; };
layout(set=0,binding=5) uniform sampler2D earthLook; // r g b, open water
layout(set=0,binding=6) uniform sampler2D earthLay;  // height, clouds, lights
float earthKm(float a) {
    a = a*255.0 - 100.0;
    return a > 0.0 ? a*a/24025.0*8.85 : -a*a/10000.0*11.0;
}
float mapLine(float off, float wide, float px) { return 1.0 - smoothstep(wide, wide + px, abs(off)); }
// p: where on the model. V, N, T: from the eye, outward, and outward before the land was bent
vec3 globe(vec3 p, vec3 V, vec3 N, vec3 T, float y) {
    int code = int(misc.y/1000.0 + 0.5) - 8, tag = int(c.a*255.0 + 0.5);
    bool dry = (code & 1) != 0, tilted = (code & 8) != 0;
    float cloudy = float(tag/31)/7.0, tall = exp2(float(tag%31)/5.6);
    vec2 tl = tilted ? vec2(0.917477, 0.397788) : vec2(1, 0); // 23.44 degrees
    p.y -= misc.z;
    p.xy = vec2(p.x*tl.x - p.y*tl.y, p.x*tl.y + p.y*tl.x);
    p /= vec3(1.0011202, 0.9977636, 1.0011202);               // a little flat at the poles
    vec3 d = normalize(p), dx = dFdx(d), dy = dFdy(d);
    float r2 = max(dot(d.xz, d.xz), 1e-5), cs = sqrt(r2);
    float lon = atan(-d.z, d.x) + 0.534, lat = asin(clamp(d.y, -1.0, 1.0));
    lon -= 2.0*PI*floor(lon/(2.0*PI) + 0.5);
    vec2 uv = vec2(lon/(2.0*PI) + 0.5, clamp(0.5 - lat/PI, 0.002, 0.998));
    // how much of the map a pixel covers, worked out by hand: across the date line it would jump otherwise
    vec2 gx = vec2((d.z*dx.x - d.x*dx.z)/r2*cs/(2.0*PI), -dx.y/cs/PI), gy = vec2((d.z*dy.x - d.x*dy.z)/r2*cs/(2.0*PI), -dy.y/cs/PI);
    vec3 E = vec3(d.z, 0, -d.x)/cs, U = vec3(-d.x*d.y, r2, -d.z*d.y)/cs; // east and north
    vec4 look = textureGrad(earthLook, uv, gx, gy), lay = textureGrad(earthLay, uv, gx, gy);
    float km = earthKm(lay.r), deep = max(-km, 0.0), wet = look.a;
    // the lie of the land, so that mountains catch the light
    float st = max(1.0/2048.0, 0.5*max(length(gx), length(gy)));
    vec2 e1 = vec2(st/max(cs, 0.05), 0), e2 = vec2(0, st);
    float a0 = earthKm(textureGrad(earthLay, uv - e1, gx, gy).r), a1 = earthKm(textureGrad(earthLay, uv + e1, gx, gy).r);
    float b0 = earthKm(textureGrad(earthLay, uv + e2, gx, gy).r), b1 = earthKm(textureGrad(earthLay, uv - e2, gx, gy).r);
    if (!dry) { a0 = max(a0, 0.0); a1 = max(a1, 0.0); b0 = max(b0, 0.0); b1 = max(b1, 0.0); }
    vec2 slope = vec2((a1 - a0)/(4.0*PI*st*6371.0), (b1 - b0)/(2.0*PI*st*6371.0))*max(tall, 5.0);
    if (!dry) slope *= 1.0 - wet;
    // from the globe to the model to the world
    Inst k = I[which];
    float sc = max(length(vec3(k.r0.x, k.r1.x, k.r2.x)), 1e-6);
    vec3 g = E*slope.x + U*slope.y;
    g.xy = vec2(g.x*tl.x + g.y*tl.y, g.y*tl.x - g.x*tl.y);
    g = vec3(dot(k.r0.xyz, g), dot(k.r1.xyz, g), dot(k.r2.xyz, g))/sc;
    vec3 M = normalize(N - g), S = v.sun.xyz;
    vec3 s = vec3(dot(vec3(k.r0.x,k.r1.x,k.r2.x), S), dot(vec3(k.r0.y,k.r1.y,k.r2.y), S), dot(vec3(k.r0.z,k.r1.z,k.r2.z), S))/sc;
    s.xy = vec2(s.x*tl.x - s.y*tl.y, s.x*tl.y + s.y*tl.x);
    float day = dot(N, S);

    vec3 q = look.rgb;
    if (dry) q = mix(q, mix(vec3(0.74,0.68,0.55), vec3(0.20,0.23,0.30), clamp(deep/7.0, 0.0, 1.0)), wet);
    else q = mix(q, mix(vec3(0.12,0.40,0.54), vec3(0.03,0.12,0.29), 1.0 - exp(-deep/1.1)), wet);
    q *= c.rgb;
    float cloud = 0.0;
    if (cloudy > 0.0) {
        vec2 off = vec2(dot(s, E)/max(cs, 0.05)/2.0, -dot(s, U))/PI*0.005;
        cloud = smoothstep(0.04, 0.9, lay.g)*cloudy;
        q *= 1.0 - 0.45*smoothstep(0.04, 0.9, textureGrad(earthLay, uv + off, gx, gy).g)*cloudy*(1.0 - cloud);
    }
    if ((code & 4) != 0) {             // a line every 15 degrees. The equator, Greenwich, and where the sun can stand overhead or stay away
        float px = max(length(dx), length(dy))*180.0/PI, la = lat*180.0/PI, lo = lon*180.0/PI, w = max(0.05, px*0.4);
        float l = max(mapLine((fract(la/15.0 + 0.5) - 0.5)*15.0, w, px), mapLine((fract(lo/15.0 + 0.5) - 0.5)*15.0*cs, w, px)*step(abs(la), 75.5))*0.38;
        l = max(l, max(mapLine(la, w*2.2, px), mapLine(lo*cs, w*2.2, px))*0.8);
        float dash = step(0.5, fract(lo/3.0));
        l = max(l, max(mapLine(abs(la) - 23.44, w*1.4, px), mapLine(abs(la) - 66.56, w*1.4, px))*dash*0.7);
        q = mix(q, vec3(0.98,0.95,0.84), l*(1.0 - 0.7*cloud));
    }
    vec3 lit = daylight(M, T, y), col = q*lit;
    float open = wet*(1.0 - cloud)*(dry ? 0.0 : 1.0), rim = pow(1.0 - max(dot(-V, N), 0.0), 4.0), up = smoothstep(-0.12, 0.35, day);
    col += v.pal[7].rgb*g_sun*pow(max(dot(reflect(V, N), S), 0.0), 70.0)*open*0.55*step(0.0, day);
    if (cloud > 0.0) col = mix(col, vec3(0.97)*daylight(normalize(mix(N, M, 0.4)), T, y), cloud);
    if ((code & 2) != 0) col += vec3(1.0,0.78,0.44)*smoothstep(0.03, 0.65, lay.b)*1.15*(1.0 - smoothstep(-0.18, 0.02, day))*(1.0 - 0.7*cloud); // towns at night
    if (!dry) col = mix(col, vec3(0.42,0.66,1.0)*min(length(v.pal[7].rgb), 1.2)*0.85, clamp(rim, 0.0, 1.0)*0.75*up); // the air, seen edge on
    return col;
}
