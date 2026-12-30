#version 450
#extension GL_GOOGLE_include_directive : enable
#include "curves.glsl"
layout(push_constant) uniform P { vec4 a, b, ink, look, dots, tone, more, curve; } p;
layout(location=0) flat out float gray; // so much light has to go into the curve for a medium gray to stay one: every curve is as bright as the others
void main() {
    gray = 1.0;
    int k = int(p.curve.x + 0.5);
    if (k > 0 && p.b.w < 0.5) {
        float lo = -5.0, hi = 6.0;
        for (int i = 0; i < 16; i++) {
            float m = (lo + hi)*0.5;
            if (curve(vec3(0.18*exp2(m)), k).g < 0.18) lo = m; else hi = m;
        }
        gray = exp2((lo + hi)*0.5);
    }
    gl_Position = vec4(vec2((gl_VertexIndex<<1)&2, gl_VertexIndex&2)*2.0-1.0, 0, 1);
}
