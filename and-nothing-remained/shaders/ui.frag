#version 450
// The alpha also says what a thing is made of: below zero is light added on top (the glow round the LCD text), 0..1 is plain paint,
// 2..3 the display's smoked glass, 4..5 the black plastic of its frame, 6..7 a segment, lit or not (matOf in ui.h). The grain is per real window pixel.
// 8..9: an item's picture. rg is then the place in the big sheet of them, b how bright
layout(location=0) in vec4 c; layout(location=0) out vec4 o;
layout(std430,set=0,binding=3) readonly buffer Sprites { uint S[]; };   // see bill.frag. S[256]: where the items' pictures start
float h21(vec2 p) { vec3 q = fract(vec3(p.xyx)*0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y)*q.z); }
float soft(vec2 p) { vec2 i = floor(p), f = fract(p); f = f*f*(3.0 - 2.0*f); return mix(mix(h21(i), h21(i + vec2(1,0)), f.x), mix(h21(i + vec2(0,1)), h21(i + vec2(1,1)), f.x), f.y); }
void main() {
    if (c.a <= 1.0) { o = vec4(c.rgb*abs(c.a), max(c.a, 0.0)); return; }
    if (c.a > 7.5) { uvec2 t = uvec2(max(floor(c.rg), vec2(0.0))); uint at = S[256] + t.y*512u + t.x, ix = (S[4096u + (at >> 2)] >> ((at & 3u)*8u)) & 255u; if (ix == 255u) discard; float a = c.a - 8.0; o = vec4(unpackUnorm4x8(S[2560u + ix]).rgb*c.b*a, a); return; }
    float m = floor(c.a*0.5), a = c.a - m*2.0; vec2 p = floor(gl_FragCoord.xy); vec3 k = c.rgb; float n = h21(p), s = soft(p*0.37 + 7.0);
    if (m < 1.5) k = k*(0.72 + 0.36*n + 0.24*s) + vec3(0.016, 0.014, 0.012)*step(0.965, n);       // glass: a fine even grain and a stray bright fleck
    else if (m < 2.5) { float e = soft(p*0.62 + 31.0); k = k*(0.50 + 0.50*n + 0.55*e) + vec3(0.085)*smoothstep(0.66, 0.95, e)*n*(0.25 + 4.0*k.g); }   // spark-eroded plastic: pebbles that catch the light where the frame faces it
    else k *= 0.86 + 0.10*n + 0.10*s;                                                              // segments: slightly uneven, like light through a diffuser
    o = vec4(k*a, a);
}
