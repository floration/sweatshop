#version 450
layout(location=0) in vec3 uv; layout(location=1) in vec4 c; layout(location=2) in float t; layout(location=0) out vec4 o;
float h(vec2 p) { return fract(sin(dot(p, vec2(12.9898,78.233)))*43758.5453); }
float nz(vec2 p) { vec2 i = floor(p), f = fract(p); f = f*f*(3.0-2.0*f); return mix(mix(h(i),h(i+vec2(1,0)),f.x), mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x), f.y); }
// premultiplied output: alpha 0 = purely additive. The whole part of uv.z picks the shape, its fraction is a parameter:
// 0 soft disc, 1 streak, 2 solid, 3 warning circle (fraction: how full), 4 puddle (seed), 5 smoke (seed), 6 thin ring
void main() {
    int k = int(floor(uv.z + 1e-4)); float q = uv.z - float(k), a = 1.0, r = length(uv.xy);
    if (k == 0) { if (r >= 1.0) discard; a = (1.0-r*r)*(1.0-r*r); }
    else if (k == 1) a = 1.0 - uv.x*uv.x;
    else if (k == 3) { if (r >= 1.0) discard; a = 0.16 + 0.34*step(r, q) + 0.9*smoothstep(0.90,0.94,r) + 0.25*step(0.5, fract((uv.x+uv.y)*4.0 - t*1.5))*0.4; }
    else if (k == 4) { float e = 0.74 + 0.24*nz(uv.xy*2.6 + q*91.0) + 0.10*nz(uv.xy*7.0 + q*37.0); if (r > e) discard; a = 0.80 + 0.35*smoothstep(e-0.12, e-0.03, r) + 0.25*smoothstep(0.62,0.70,nz(uv.xy*3.0 + vec2(t*0.25, q*50.0))); }
    else if (k == 5) { if (r >= 1.0) discard; float n = nz(uv.xy*2.1 + q*60.0 + vec2(0,-t*0.3))*0.65 + nz(uv.xy*5.0 + q*20.0)*0.35; a = smoothstep(0.0, 0.55, (1.0-r) - (1.0-n)*0.42); }
    else if (k == 6) { a = smoothstep(0.84,0.93,r)*(1.0 - smoothstep(0.95,1.0,r)); if (a <= 0.0) discard; }
    o = c*a;
}
