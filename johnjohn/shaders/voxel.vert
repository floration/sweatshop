#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
layout(location = 1) in uint data;
layout(location = 2) in vec4 nrm;
layout(location = 3) in uint mat;            // bits 30-31: 0 = textured by the world, 1 = carries its own material space, 2 = a direction on an eyeball
layout(location = 8) out vec3 lc;
layout(location = 9) flat out uint lf;
layout(location = 10) out float occ;         // how deep in a crease, 0..1
layout(location = 0) out vec3 wp;
layout(location = 1) out vec3 n;
layout(location = 2) flat out uint type;
layout(location = 3) out float ao;
layout(location = 4) out float light;
layout(location = 5) out float ex;
layout(location = 6) flat out uint exFlat;
layout(location = 7) out float glow;
void main() {
    type = data & 255u;
    ao = float((data >> 8) & 3u) / 3.0;
    light = float((data >> 10) & 31u) / 31.0;
    uint wob = (data >> 15) & 1u;
    exFlat = (data >> 16) & 255u;
    ex = float(exFlat) / 255.0;
    glow = float((data >> 24) & 31u) / 31.0;
    vec3 p = pos; lf = mat >> 30; lc = vec3(float(mat & 1023u), float((mat >> 10) & 1023u), float((mat >> 20) & 1023u)) / 1023.0; lc = lf == 2u ? lc * 2.0 - 1.0 : lc * 16.0 - 8.0; occ = max(nrm.w, 0.0);
    if (type == 37u) {   // 200 and up: a head on something's shoulders, its radius in hundredths
        float R = exFlat >= 200u ? float(exFlat - 200u) * 0.01 : 0.88; vec3 nn = normalize(nrm.xyz), c = pos - nn * R, sd, up; vec3 q = facePose(nn, c, float(exFlat), sd, up);
        p += nn * (faceH(q.xy, faceOpen(length(pc.cam.xyz - c), float(exFlat))) * smoothstep(0.05, 0.4, q.z) * R); p -= sd * dot(p - c, sd) * (0.20 + 0.16 * smoothstep(0.1, -0.8, q.y));   // a skull is not a ball: narrow, narrower at the jaw
        if (exFlat < 200u && length(pc.cam.xyz - c) < 26.0) p = c;   // this close the game draws a sculpted head instead
    }
    if (wob == 1u) {
        // the whole world breathes with the heartbeat, harder in a fever
        float pu = pulse() * (1.0 + fever() * 0.8);
        vec3 q = p * 0.13;
        vec3 off = vec3(vnoise(q), vnoise(q + 11.3), vnoise(q + 23.7));
        p += off * (0.05 + pu * 0.09);
        p.y += sin(pc.cam.w * 1.1 + p.x * 0.31 + p.z * 0.23) * 0.03;
        if (type == 12u && exFlat == 255u) p.xz += vec2(sin(pc.cam.w * 1.7 + pos.x * 0.7), cos(pc.cam.w * 1.3 + pos.z * 0.6)) * (0.12 + rain() * 0.2);
        if (type == 36u) p += nrm.xyz * (0.05 + pu * 0.13 + vnoise(nrm.xyz * 1.7 + float(exFlat)) * 0.22);                                   // boils throb
        if (type == 35u) p += nrm.xyz * vnoise(nrm.xyz * 2.0 + vec3(0.0, pc.cam.w * 1.5, float(exFlat))) * 0.09;   // something turns over inside the egg
        if (type == 32u) p.xz += vec2(sin(pc.cam.w * 1.3 + pos.y * 0.8 + pos.x), cos(pc.cam.w * 1.1 + pos.y * 0.7 + pos.z)) * (0.035 + pu * 0.02);   // hanging sinew sways
    }
    wp = p; n = nrm.xyz;
    gl_Position = pc.vp * vec4(p, 1.0);
}
