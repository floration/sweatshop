// planetnear.glsl - the part of the Earth, 1 to 1,000, that its buildings need as well: which way is which, sunlight through the air, and a
// little air in front of something close. Included by planet.glsl and mesh.frag
const float ER = 6371.0;
const vec3 OVAL = vec3(1.0011202, 0.9977636, 1.0011202);
vec3 toGeo(vec3 w) { return vec3(dot(v.gx.xyz, w), dot(v.gy.xyz, w), dot(v.gz.xyz, w)); }
vec3 toWorld(vec3 g) { return v.gx.xyz*g.x + v.gy.xyz*g.y + v.gz.xyz*g.z; }
// The air gets thinner by e every 8 m, and the haze in it every 1.3 m
const vec3 BLUE = vec3(0.0058, 0.0135, 0.0331);
const float MILK = 0.0045, AIR_TOP = 75.0;
float slant(float X, float h, float mu) { // how much air lies that way, against straight up from the sea
    float c = 1.2533*sqrt(X + h);
    if (mu >= 0.0) return c/(c*mu + 1.0)*exp(-h);
    float x0 = sqrt(max(1.0 - mu*mu, 0.0))*(X + h);
    return min(2.0*1.2533*sqrt(x0)*exp(min(X - x0, 30.0)) - c/(1.0 - c*mu)*exp(-h), 1e5);
}
vec3 sunAt(float h, float mu) { // what is left of the sun at this height, when it stands that high
    h = max(h, 0.0);
    return exp(-BLUE*8.0*slant(ER/8.0, h/8.0, mu) - MILK*1.1*1.3*slant(ER/1.3, h/1.3, mu));
}
// How bright the air is taken to be. An eye down here is used to less light than one looking at the whole ball, and what stands close is
// seen clearer than a camera would see it. t: how far something is, below 0 for the sky
float airLight(float t) { return mix(15.0, 7.0, smoothstep(12.0, 220.0, v.gair.w))*(t < 0.0 ? 1.0 : mix(0.55, 1.0, smoothstep(30.0, 420.0, t))); }
vec2 phases(float mu) {
    const float g = 0.76;
    return vec2(0.0596831*(1.0 + mu*mu), 0.0795775*(1.0 - g*g)/pow(max(1.0 + g*g - 2.0*g*mu, 1e-3), 1.5));
}
vec3 shoulder(vec3 c) { return mix(c, 0.55 + 0.45*(1.0 - exp(-(c - 0.55)/0.45)), step(vec3(0.55), c)); } // so that snow in the sun is not all the same white
vec3 skyFill(float day) { return vec3(0.15,0.19,0.27)*smoothstep(-0.14, 0.30, day); }
vec3 planetNear(vec3 ray, float t, vec3 lin) { // for less than 100 m of it
    vec3 S = normalize(toGeo(v.sun.xyz)/OVAL);
    float h = max(v.gair.w*0.6, 0.0), dr = exp(-h/8.0)*t, dm = exp(-h/1.3)*t;
    vec2 p = phases(dot(normalize(toGeo(ray)), S));
    return lin*exp(-BLUE*dr - MILK*1.1*dm) + 1.0 - exp(-(BLUE*p.x*dr + MILK*p.y*dm)*sunAt(h, dot(v.globe.xyz, S))*airLight(t));
}
