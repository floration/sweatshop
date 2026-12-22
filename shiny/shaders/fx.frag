#version 460
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 2) in vec4 vC; layout(location = 3) in vec3 vM; layout(location = 4) in vec2 vUV; layout(location = 5) flat in int vK;
layout(location = 0) out vec4 o;
// soft billboards: flame, sparks, steam, beams. vM.x = brightness, vM.y = how much it covers what is behind (0 = pure light)
void main() {
    float d = vK == 1 ? abs(vUV.y) : length(vUV); float f = clamp(1. - d, 0., 1.); f = vK == 2 ? smoothstep(0., .5, f) : f * f * (3. - 2. * f);
    float a = f * vC.a; o = vec4(vC.rgb * a * (1. + vM.x * 12.), a * vM.y);
}
