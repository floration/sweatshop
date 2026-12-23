struct Inst { vec4 r0, r1, r2, tint, misc; };  // misc: material, flash, texel density, seed
layout(std430,set=0,binding=1) readonly buffer Insts { Inst I[]; };
vec3 place(Inst k, vec3 pos, vec3 s) {
    vec3 d = vec3(k.r0.w,k.r1.w,k.r2.w) - v.cam.xyz; d.xz -= WORLD*floor(d.xz/WORLD + 0.5);
    vec3 rel = d + vec3(dot(k.r0.xyz,pos), dot(k.r1.xyz,pos), dot(k.r2.xyz,pos)); int mat = int(k.misc.x + 0.5);
    if (mat == 7) rel = sway(rel, pos*s, vec3(k.r0.w,k.r1.w,k.r2.w), 1.0);
    if (mat == 9) {   // strung between two walls: swings, and whatever hangs lower swings more
        float t = clamp(-pos.z, 0.0, 1.0), a = 4.0*t*(1.0-t), w = sin(v.cam.w*1.3 + k.misc.w + t*3.0)*0.6 + sin(v.cam.w*2.9 + t*14.0 + k.misc.w)*0.4;
        rel += vec3(k.r0.x,k.r1.x,k.r2.x)/s.x*w*(0.10*a + 0.10*max(0.0,-pos.y))*v.misc.y;
    }
    return rel;
}
vec3 scaleOf(Inst k) { return vec3(length(vec3(k.r0.x,k.r1.x,k.r2.x)), length(vec3(k.r0.y,k.r1.y,k.r2.y)), length(vec3(k.r0.z,k.r1.z,k.r2.z))); }
