#version 460
layout(set = 0, binding = 0) uniform sampler2D src; layout(set = 0, binding = 1) uniform sampler2D b0; layout(set = 0, binding = 2) uniform sampler2D b1; layout(set = 0, binding = 3) uniform sampler2D b2; layout(set = 0, binding = 4) uniform sampler2D b3; layout(set = 0, binding = 5) uniform sampler2D b4; layout(set = 0, binding = 6) uniform sampler2D ui;
layout(location = 0) in vec2 q; layout(location = 0) out vec4 o;
layout(push_constant) uniform P { vec4 a, b, c, d, e, f; } pc;   // a: res, time, fade. b: exposure, bloom, vignette, saturation. c: flash rgb, amount. d: blur, glitch, sun x, sun y. e: sun shafts, contrast, dim, - . f: tint
float hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
vec3 aces(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }
void main() {
    vec2 uv = q * 0.5 + 0.5; float t = pc.a.z, gl = pc.d.y; vec2 suv = uv;
    if (gl > 0.01) { float r = floor(uv.y * 34.0), n = hash(vec2(r, floor(t * 22.0))); suv.x += (n - 0.5) * 0.11 * gl * step(0.62, n); }
    vec2 ctr = vec2(0.5, 0.44); vec2 d = suv - ctr; float rr = length(d * vec2(pc.a.x / pc.a.y, 1.0)); float k = pc.d.x * 0.55 * smoothstep(0.42, 1.10, rr);     // only the outer edge smears: the scenery is worth seeing
    vec3 c = vec3(0.0); float j = hash(gl_FragCoord.xy + t) ;
    if (k > 0.002) { for (int i = 0; i < 14; i++) { float s = (float(i) + j) / 14.0; c += texture(src, ctr + d * (1.0 - s * k * 0.21)).rgb; } c /= 14.0;
        float an = atan(d.y, d.x) * 46.0, ln = hash(vec2(floor(an), floor(t * 30.0))); c += c * step(0.93, ln) * smoothstep(0.5, 0.1, abs(fract(an) - 0.5)) * smoothstep(0.50, 1.0, rr) * smoothstep(0.75, 1.5, pc.d.x) * 0.9; }   // the air itself, only flat out
    else c = texture(src, suv).rgb;
    if (gl > 0.01) c = vec3(texture(src, suv + vec2(0.012 * gl, 0.0)).r, c.g, texture(src, suv - vec2(0.012 * gl, 0.0)).b);
    vec3 bl = texture(b0, suv).rgb * 0.30 + texture(b1, suv).rgb * 0.26 + texture(b2, suv).rgb * 0.20 + texture(b3, suv).rgb * 0.14 + texture(b4, suv).rgb * 0.10;
    c += bl * pc.b.y;
    if (pc.e.x > 0.01) { vec2 sp = pc.d.zw; vec2 st = (suv - sp) / 26.0; vec3 s = vec3(0.0); vec2 p = suv - st * j; float w = 1.0; for (int i = 0; i < 24; i++) { p -= st * 0.92; if (abs(p.x - 0.5) < 0.5 && abs(p.y - 0.5) < 0.5) s += min(texture(b1, p).rgb, vec3(6.0)) * w; w *= 0.955; } c += s / 24.0 * pc.e.x; }
    c *= pc.b.x; c = aces(c);
    float l = dot(c, vec3(0.2126, 0.7152, 0.0722)); c = mix(vec3(l), c, pc.b.w); c = 0.18 * pow(max(c, vec3(0.0)) / 0.18, vec3(pc.e.y)); c *= pc.f.rgb;
    c *= 1.0 - pc.b.z * smoothstep(0.35, 1.05, length((uv - 0.5) * vec2(1.25, 1.0)) * 1.35);
    c = mix(c, pc.c.rgb, pc.c.w); c *= pc.e.z; c = pow(max(c, vec3(0.0)), vec3(1.0 / 2.2)); if (gl > 0.01) c += (hash(floor(gl_FragCoord.xy / 3.0) + t) - 0.5) * 0.25 * gl;
    vec4 h = texture(ui, uv); if (gl > 0.05) h = texture(ui, suv);
    c = c * (1.0 - h.a) + h.rgb; c *= pc.a.w; c += (hash(gl_FragCoord.xy + t * 1.7) - 0.5) / 255.0; o = vec4(c, 1.0);
}
