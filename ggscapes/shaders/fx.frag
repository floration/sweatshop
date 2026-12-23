#version 450
layout(location=0) in vec3 uv;
layout(location=1) in vec4 c;
layout(location=0) out vec4 o;
// premultiplied: alpha 0 only adds light. uv.z picks the shape: 0 soft disc, 1 streak, 2 solid, 3 ring
void main() {
    float a = 1.0;
    if (uv.z < 0.5) {
        float r = dot(uv.xy,uv.xy);
        if (r >= 1.0) discard;
        a = (1.0-r)*(1.0-r);
    } else if (uv.z < 1.5) a = 1.0 - uv.x*uv.x;
    else if (uv.z > 2.5) a = max(0.0, 1.0 - abs(length(uv.xy) - 0.78)*5.5);
    o = c * a;
}
