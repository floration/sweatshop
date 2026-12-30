#version 450
#extension GL_GOOGLE_include_directive : enable
#define NO_DEEP
#include "passes.glsl"
// How much of the sky things nearby take away, at half the size. T0: the depth. x: how open, y: how far away, for the blur in mix.frag
layout(location=0) out vec4 o;
vec3 at(vec2 uv) { return rayAt(uv)*zOf(textureLod(T0, uv, 0.0).r); }
void main() {
    vec2 uv = gl_FragCoord.xy*q.size.xy, px = q.size.zw;
    float d = textureLod(T0, uv, 0.0).r;
    if (d <= 0.0) { o = vec4(1, 1e5, 0, 1); return; }
    float z = zOf(d);
    vec3 P = rayAt(uv)*z, l = P - at(uv - vec2(px.x,0)), r = at(uv + vec2(px.x,0)) - P, u = P - at(uv - vec2(0,px.y)), w = at(uv + vec2(0,px.y)) - P;
    vec3 N = normalize(cross(dot(l,l) < dot(r,r) ? l : r, dot(u,u) < dot(w,w) ? u : w));
    if (dot(N, P) > 0.0) N = -N;
    float R = clamp(0.055*z, 0.45, 9.0)*q.a.y, reach = min(R/(z*v.up.w)*0.5, 0.16), turn = ign(gl_FragCoord.xy + q.now.z*5.588238)*6.2831853, sum = 0.0;
    const int MANY = 12;
    for (int i = 0; i < MANY; i++) {
        float k = (float(i) + 0.5)/float(MANY), a = turn + float(i)*2.3999632;
        vec2 t = uv + vec2(cos(a)*v.up.w/v.right.w, sin(a))*reach*k;
        if (t.x < 0.0 || t.y < 0.0 || t.x > 1.0 || t.y > 1.0) continue;
        vec3 e = at(t) - P;
        float ee = dot(e, e), f = max(1.0 - ee/(R*R), 0.0);
        sum += f*max(dot(e, N) - 0.0025*z - 0.01*R, 0.0)/(sqrt(ee) + 0.02*R);
    }
    o = vec4(clamp(1.0 - 2.1*sum/float(MANY), 0.0, 1.0), z, 0, 1);
}
