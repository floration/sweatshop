#version 450
layout(set=0,binding=0) uniform sampler2D img;
layout(push_constant) uniform P { vec4 a; vec4 b; } p;   // a: W, H, time, white flash. b: hurt, fade
layout(location=0) out vec4 o;
void main() {
    vec2 px = gl_FragCoord.xy; vec2 uv = px / p.a.xy;
    float uw = p.b.z;   // under water the whole picture wobbles a little
    uv += vec2(sin(uv.y*26.0 + p.a.z*2.1), cos(uv.x*21.0 + p.a.z*1.7)) * 0.0016 * uw;
    vec3 c = texture(img, uv).rgb;
    vec3 bl = vec3(0.0);   // a little bloom off the hot parts (lasers, bullet cores, the sun)
    for (int i = 0; i < 12; i++) {
        float an = float(i) * 0.5236 + 0.3; float rr = (i & 1) == 0 ? 2.5 : 5.0;
        vec3 s = texture(img, uv + vec2(cos(an), sin(an)) * rr / p.a.xy).rgb;
        bl += max(s - 0.85, 0.0);
    }
    c += bl * 0.10;
    c = c / (1.0 + max(c - 0.9, 0.0) * 0.6);
    vec2 q = uv - 0.5; float r2 = dot(q, q);
    c *= 1.0 - r2 * 0.75;
    c = mix(c, vec3(1.0), p.a.w);
    c = mix(c, vec3(0.85, 0.04, 0.06), clamp(p.b.x * (0.25 + 2.2 * r2), 0.0, 1.0));
    c *= p.b.y;
    o = vec4(clamp(c, 0.0, 1.0), 1.0);   // the RDP pass after this does the 16-bit dither
}
