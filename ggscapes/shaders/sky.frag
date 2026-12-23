#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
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
}
