#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec2 uv; layout(location=1) flat in int shape; layout(location=2) in vec4 c; layout(location=3) in float dist;
layout(location=0) out vec4 o;
// premultiplied alpha out: alpha 0 adds light, alpha 1 covers
void main() {
    float r = length(uv); vec3 cc = c.rgb; float a = c.a; vec4 res;
    if (shape == 0) {   // soft spark
        float i = exp(-r*r*5.0) * (1.0 - smoothstep(0.75, 1.0, r));
        res = vec4((cc*i*2.0 + vec3(1.0)*exp(-r*r*40.0)) * a, 0.0);
    } else if (shape == 1) {   // beam: uv.y runs across it
        float x = abs(uv.y); float i = exp(-x*x*6.0); float core = exp(-x*x*70.0);
        res = vec4((cc*i*1.8 + vec3(1.0)*core*1.2) * a, 0.0);
    } else if (shape == 2) {   // thin ring
        float i = smoothstep(0.16, 0.0, abs(r - 0.8));
        res = vec4(cc*i*a*1.5, i*a*0.3);
    } else if (shape == 4) {   // god ray: uv.x runs from the surface (0) down to the floor (1)
        float x = abs(uv.y); float i = exp(-x*x*2.5) * (1.0 - x) * smoothstep(0.0, 0.08, uv.x) * pow(1.0 - uv.x, 1.6);
        res = vec4(cc * i * a, 0.0);
    } else if (shape == 5) {   // bullet trail: solid colour, soft edges, fading out toward the tail (uv.x 1)
        float k = 1.0 - uv.x; float al = a * k * k * smoothstep(1.0, 0.55, abs(uv.y));
        res = vec4(cc * al, al);
    } else if (shape == 6) {   // goochie: a solid beam (the zap and its lightning): paints its colour, soft edges, a bright middle
        float x = abs(uv.y); float al = a * smoothstep(1.0, 0.45, x);
        res = vec4(mix(cc, vec3(1.0, 1.0, 0.92), exp(-x*x*14.0) * 0.55) * al, al);
    } else if (shape == 7) {   // goochie: a bank of mist: covers instead of adding light, so layers never pile up to white; wispy, soft all round
        float x = abs(uv.y), sd = floor(c.r * 255.0 + 0.5) * 3.7 + floor(c.g * 255.0 + 0.5) * 1.3;
        float n = vnoise(vec2(uv.x * 7.0 + sd + v.cam.w * 0.05, uv.y * 1.3 + sd), 71) * 0.65 + vnoise(vec2(uv.x * 19.0 + sd - v.cam.w * 0.08, uv.y * 2.6), 72) * 0.35;
        float al = a * (1.0 - x * x) * (1.0 - x * x) * smoothstep(0.0, 0.25, uv.x) * smoothstep(1.0, 0.75, uv.x) * smoothstep(0.22, 0.72, n);
        res = vec4(cc * al, al);
    } else if (shape == 8) {   // a flat piece of plain colour, see-through by a (rainbow bands, the light at the end of the tunnel)
        res = vec4(cc * a, a);
    } else {   // enemy bullet: white hot core, coloured body, dark rim so it reads against the sun
        if (r > 1.0) discard;
        float rim = smoothstep(0.78, 0.86, r);
        vec3 body = mix(vec3(1.0), cc, smoothstep(0.22, 0.55, r)) * 1.35;
        res = vec4(mix(body, vec3(0.03, 0.0, 0.04), rim) * a, a);
    }
    float fd = 1.0 - exp(-pow(dist / (v.fogCol.w * 1.3), 2.2));
    o = res * (1.0 - fd);
}
