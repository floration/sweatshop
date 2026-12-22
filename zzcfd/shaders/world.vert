#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
layout(location = 1) in vec4 nrm;
layout(location = 2) in vec4 col;
layout(location = 3) in vec4 light;
layout(location = 4) in uint type;
layout(location = 0) out vec3 wp;
layout(location = 1) out vec3 n;
layout(location = 2) out vec4 vcol;
layout(location = 3) out vec4 vlight;
layout(location = 4) flat out uint vtype;
out float gl_ClipDistance[1];
void main() {
    wp = pos; n = nrm.xyz; vcol = col; vlight = light; vtype = type;
    gl_Position = views[pc.view].vp * vec4(pos, 1.0);
    // flag 2: the doorway is being pushed to the far plane so another place can be drawn inside it
    if (pc.flag == 2u) gl_Position.z = gl_Position.w;
    gl_ClipDistance[0] = dot(views[pc.view].clip, vec4(pos, 1.0));
}
