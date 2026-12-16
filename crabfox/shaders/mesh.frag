#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 n_; layout(location=2) in vec3 wp; layout(location=3) flat in vec4 c; layout(location=4) flat in int mat;
layout(location=0) out vec4 o;
layout(set=0, binding=1) uniform sampler2DArray matcap;   // layer 0 the crab, layer 1 the enemy bullets

vec3 ocean(vec3 dir, float d) {
    float t = v.cam.w;
    vec2 q = vec2(wp.x, wp.z - v.misc.x);   // track coordinates: the pattern rushes at you as the world scrolls
    float w1 = sin(q.y*0.28 + sin(q.x*0.045)*2.2 + t*1.4);
    float w2 = sin(q.x*0.19 + q.y*0.11 - t*1.1);
    float w3 = sin(q.y*0.9 + q.x*0.35 + t*2.6);
    vec3 n = normalize(vec3(w2*0.05 + w3*0.03, 1.0, w1*0.09 + w3*0.04));
    vec3 col = mix(vec3(0.015, 0.05, 0.13), vec3(0.05, 0.20, 0.32), 0.5 + 0.3*w1);
    vec2 g = q / 9.0; vec2 fw = max(fwidth(g), vec2(1e-4)); vec2 gl = abs(fract(g - 0.5) - 0.5) / fw;
    float line = (1.0 - min(min(gl.x, gl.y), 1.0)) * (1.0 - smoothstep(0.25, 0.6, max(fw.x, fw.y)));
    col += vec3(1.0, 0.30, 0.75) * line * 0.55 * exp(-d*0.006);
    vec3 r = reflect(dir, n); r.y = abs(r.y);
    float fres = 0.12 + 0.88*pow(1.0 - max(dot(-dir, n), 0.0), 5.0);
    col = mix(col, skyCol(r), clamp(fres, 0.0, 0.85));
    return col;
}

void main() {
    float d = length(rel); vec3 dir = rel / max(d, 1e-4);
    vec3 col;
    if (mat == 2) col = ocean(dir, d);
    else {
        vec3 n = normalize(n_);   // smooth normals, always pointing out of the piece
        vec3 base = c.rgb;
        if (mat == 1) col = base * 1.6;
        else if (mat >= 3) {   // matcap, looked up in a frame that faces the eye so off-centre things don't smear
            vec3 e = -dir; vec3 ax = normalize(vec3(e.z, 0.0, -e.x)); vec3 ay = cross(e, ax);
            vec2 uv = vec2(dot(ax, n), -dot(ay, n)) * 0.49 + 0.5;
            col = texture(matcap, vec3(uv, float(mat - 3))).rgb * base;
            col += base * lights(rel, n) * 0.5;
        }
        else {
            vec3 key = normalize(vec3(-0.35, 0.85, 0.6));
            float k = max(dot(n, key), 0.0);
            float rim = pow(1.0 - max(dot(n, -dir), 0.0), 3.0);
            float back = max(dot(n, sunDir()), 0.0);
            col = base * (v.sun.w + k*0.9) + base * vec3(1.0, 0.55, 0.35) * back * 0.45 + vec3(1.0, 0.55, 0.40) * rim * 0.30;
            col += base * lights(rel, n);
        }
    }
    o = vec4(mix(col, haze(dir), fogAmt(d)), 1.0);
}
