#version 450
layout(set = 0, binding = 0) uniform Frame {
    vec2 res; float time; float frame;
    vec3 camPos; float aspect;
    vec3 camRight; float pxSize;
    vec3 camUp; float tanHalf;
    vec3 camFwd; float zA;
    vec3 sunDir; float zB;
};
layout(push_constant) uniform Object { mat4 model; };
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;
layout(location = 0) out vec3 vP;
layout(location = 1) out vec3 vN;
layout(location = 2) out vec3 vW;
layout(location = 3) out vec2 vUv;
layout(location = 4) out vec3 vO;
void main() {
    vec3 s = vec3(dot(model[0].xyz, model[0].xyz), dot(model[1].xyz, model[1].xyz), dot(model[2].xyz, model[2].xyz));
    vP = aPos;
    vO = aNormal;
    vUv = aUv;
    vN = mat3(model) * (aNormal / max(s, vec3(1e-8)));
    vW = (model * vec4(aPos, 1.0)).xyz;
    vec3 d = vW - camPos;
    float z = dot(d, camFwd);
    gl_Position = vec4(dot(d, camRight) / (tanHalf * aspect), -dot(d, camUp) / tanHalf, z * zA + zB, z);
}
