#version 450
layout(location=0) in vec3 uv; layout(location=1) in vec4 c; layout(location=0) out vec4 o;
// premultiplied output: alpha 0 = purely additive. uv.z picks the shape: 0 soft disc, 1 streak, 2 solid, 3 ring, 4 soft shadow
void main() {
    float a = 1.0, r = dot(uv.xy, uv.xy);
    if (uv.z < 0.5) { if (r >= 1.0) discard; a = (1.0-r)*(1.0-r); }
    else if (uv.z < 1.5) a = 1.0 - uv.x*uv.x;
    else if (uv.z > 3.5) { if (r >= 1.0) discard; a = smoothstep(1.0, 0.2, sqrt(r)); }
    else if (uv.z > 2.5) { float d = sqrt(r); a = smoothstep(0.65, 0.88, d) * smoothstep(1.0, 0.9, d); }
    o = c * a;
}
