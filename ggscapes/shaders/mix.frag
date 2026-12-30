#version 450
#extension GL_GOOGLE_include_directive : enable
#define NO_DEEP
#include "passes.glsl"
// Everything together. T0 the scene, T1 its depth, T2 how open it is (ao.frag), T3 to T6 what is bright, T7 the sun's rays
// a: strength of ao, bloom, rays, reflections   b: color of the rays
layout(location=0) out vec4 o;
float openAt(vec2 uv, float z) { // smoothed, but not over edges
    vec2 px = 1.0/vec2(textureSize(T2, 0)), g = uv/px - 0.5, f = fract(g);
    ivec2 i = ivec2(floor(g)), mx = textureSize(T2, 0) - 1;
    float s = 0.0, w = 1e-4;
    for (int y = -1; y <= 2; y++)
        for (int x = -1; x <= 2; x++) {
            vec2 t = texelFetch(T2, clamp(i + ivec2(x,y), ivec2(0), mx), 0).xy, e = 1.0 - smoothstep(0.6, 2.4, abs(vec2(x,y) - f));
            float k = e.x*e.y*exp(-abs(t.y - z)/(0.03*z + 0.02)*2.0) + 1e-5;
            s += t.x*k;
            w += k;
        }
    return clamp(s/w, 0.0, 1.0);
}
vec4 mirrored(vec3 P, vec3 R, float z0) { // what stands on the other shore. a: how sure
    float t = 0.02*z0 + 0.15, last = 0.0, j = ign(gl_FragCoord.xy + q.now.z*5.588238);
    t *= 0.7 + 0.6*j;
    for (int i = 0; i < 34; i++) {
        float z, d;
        vec2 uv = uvOf(P + R*t, z);
        if (z < NEAR || uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0) return vec4(0);
        d = textureLod(T1, uv, 0.0).r;
        if (d > 0.0 && z > zOf(d)) {
            float a = last, b = t;
            for (int k = 0; k < 5; k++) {
                float m = (a + b)*0.5, zz;
                vec2 u2 = uvOf(P + R*m, zz);
                float dd = textureLod(T1, u2, 0.0).r;
                if (dd > 0.0 && zz > zOf(dd)) b = m, uv = u2, z = zz; else a = m;
            }
            float dd = textureLod(T1, uv, 0.0).r;
            if (z - zOf(dd) > (b - last)*1.5 + 0.03*z) { // that stands in front of it, and it goes on behind
                last = t;
                t *= 1.22;
                continue;
            }
            vec4 c = textureLod(T0, uv, 0.0);
            if (c.a < 0.75) return vec4(0);                            // water in water
            vec2 e = smoothstep(vec2(0.0), vec2(0.08), uv)*smoothstep(vec2(1.0), vec2(0.92), uv);
            return vec4(min(c.rgb, vec3(2.0)), e.x*e.y);
        }
        last = t;
        t *= 1.22;
    }
    return vec4(0);
}
void main() {
    vec2 uv = gl_FragCoord.xy*q.size.xy;
    vec4 s = texelFetch(T0, ivec2(gl_FragCoord.xy), 0);
    float d = texelFetch(T1, ivec2(gl_FragCoord.xy), 0).r;
    vec3 c = s.rgb, ray = rayAt(uv), V = normalize(ray);
    bool water = d > 0.0 && s.a < 0.75;
    if (d > 0.0) {
        float z = zOf(d), far_ = haze(z*length(ray));
        if (water && q.a.w > 0.0) {
            vec3 P = ray*z, w = vec3(P.x + v.cam.x + v.walk.x, 0.0, P.z + v.cam.z + v.walk.z);
            float calm = 1.0 - smoothstep(20.0, 160.0, z), tm = v.cam.w;
            vec2 lean = vec2(vnoise(w.xz*0.5 + tm*0.2, 31) - 0.5, vnoise(w.xz*0.5 - tm*0.17 + 9.0, 32) - 0.5)*0.050 + (vec2(vnoise(w.xz*2.6 + tm*0.7, 33) - 0.5, vnoise(w.xz*2.6 - tm*0.6, 34) - 0.5))*0.045*calm;
            vec3 R = reflect(V, normalize(vec3(lean.x, 1.0, lean.y)*vec3(1.0, -v.env.w, 1.0)));
            vec4 m = mirrored(P, R, z);
            c = max(c + (m.rgb - air(R))*(m.a*q.a.w*s.a/0.7), vec3(0));
        }
        if (q.a.x > 0.0 && !water) {
            float a = mix(1.0, openAt(uv, z), q.a.x*(1.0 - far_)), l = dot(c, vec3(0.30,0.59,0.11));
            a = mix(a, 1.0, 0.45*smoothstep(0.45, 0.95, l));           // less in the sun, and none on what glows
            c *= mix(vec3(a), vec3(1), (1.0 - a)*c*0.6);               // light goes on from one bright wall to the next
        }
    }
    if (q.a.y > 0.0) c += (textureLod(T3, uv, 0.0).rgb*0.30 + textureLod(T4, uv, 0.0).rgb*0.28 + textureLod(T5, uv, 0.0).rgb*0.24 + textureLod(T6, uv, 0.0).rgb*0.18)*q.a.y*(1.0 - 0.6*clamp(c, 0.0, 1.0));
    if (q.a.z > 0.0) {
        float to = max(dot(V, v.sun.xyz), 0.0), air_ = d > 0.0 ? 1.0 - exp(-zOf(d)/90.0) : 0.65;
        c += q.b.rgb*textureLod(T7, uv, 0.0).r*(pow(to, 6.0)*0.30 + pow(to, 40.0)*0.25)*q.a.z*air_*(1.0 - 0.6*clamp(c, 0.0, 1.0));
    }
    o = vec4(c, s.a);
}
