#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "planet.glsl"
layout(location=0) in vec3 dir;
layout(location=1) in vec2 uv;
layout(location=0) out vec4 o;
void main() {
    vec3 d = normalize(dir);
    if (v.fwd.w > 0.5 && v.fwd.w < 1.5) { // the whole sky on one picture, north in the middle
        float yaw = (uv.x - 0.5)*2.0*PI, pit = (0.5 - uv.y)*PI;
        d = vec3(sin(yaw)*cos(pit), sin(pit), -cos(yaw)*cos(pit));
    }
    o = vec4(skyCol(d), 1);
    if (v.cave2.x > 0.5) {                // out of a cave one only sees it through a hole
        float h = roofAt(v.cam.xz), see = 1.0;
        if (h < 9e4) {
            float t = (h - v.cam.y)/max(d.y, 1e-3);
            see = d.y > 0.0 && t < 500.0 ? smoothstep(0.02, 0.2, holeAt(v.cam.xz + d.xz*t)) : 0.0;
        }
        o.rgb = inCaveAir(o.rgb*see, d, 400.0);
    }
    if (v.sea.w > 0.5) {
        float from, path = seaPath(d, 1.0e5, from);
        o.rgb = inSea(o.rgb, d, 1.0e5);
        if (path > 0.0 && v.sea.w < 1.5 && v.seaCut.w < 0.5) o.rgb = mix(o.rgb, air(d), haze(from));
    }
    if (v.globe.w > 0.0) o.rgb = planetAir(d, -1.0, o.rgb, 18); // over the Earth, 1 to 1,000: all of space seen through its air
    if (v.st[2].z > 0.5) o.a = 0.0;
}
