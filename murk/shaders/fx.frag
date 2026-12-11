#version 450
layout(location=0) in vec3 uv; layout(location=1) in vec4 c; layout(location=0) out vec4 o;
// premultiplied output: alpha 0 = purely additive. uv.z picks the shape: 0 soft disc, 1 streak, 2 solid, 3 lit sphere (a billboard bead), 4 chunky opaque blob (a 6x6 pixel disc)
void main() {
    float a = 1.0;
    if (uv.z > 3.5) { vec2 g = (floor((uv.xy * 0.5 + 0.5) * 6.0) + 0.5) / 6.0 * 2.0 - 1.0; if (dot(g, g) > 0.95) discard;
        float sh = g.y > 0.3 ? 1.12 : (g.y < -0.4 ? 0.82 : 1.0); o = vec4(c.rgb * sh, c.a); return; }
    if (uv.z > 2.5) { float r = dot(uv.xy,uv.xy); if (r >= 1.0) discard; vec3 n = vec3(uv.xy, sqrt(1.0-r)); float l = clamp(dot(n, normalize(vec3(-0.45,0.65,0.62))), 0.0, 1.0);
        o = vec4(c.rgb*(0.30 + 0.70*l) + vec3(0.55,0.52,0.48)*pow(l, 14.0)*c.a, c.a); return; }
    if (uv.z < 0.5) { float r = dot(uv.xy,uv.xy); if (r >= 1.0) discard; a = (1.0-r)*(1.0-r); } else if (uv.z < 1.5) a = 1.0 - uv.x*uv.x;
    o = c * a;
}
