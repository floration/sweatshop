// Shared by every scene shader: the camera and the light.
layout(set=0, binding=0) uniform View {
    mat4 vp;
    vec4 cam;     // xyz eye, w time
    vec4 sun;     // xyz direction toward the sun
    vec4 fogc;    // rgb horizon/fog colour, w fog density
    vec4 sky;     // rgb zenith colour
    vec4 env;     // x corruption under the eye (reddens the world), y heartbeat pulse
    vec4 right;   // xyz, w tan(half fov x)
    vec4 up;      // xyz, w tan(half fov y)
    vec4 fwd;
} v;

vec3 skyColor(vec3 d) {
    float h = clamp(d.y, -0.2, 1.0);
    vec3 c = mix(v.fogc.rgb, v.sky.rgb, smoothstep(0.0, 0.5, h));
    float s = max(dot(d, v.sun.xyz), 0.0);
    c += vec3(1.0, 0.75, 0.5) * pow(s, 8.0) * 0.25 + vec3(1.0, 0.9, 0.7) * smoothstep(0.9985, 0.9993, s);
    return c;
}
vec3 applyFog(vec3 col, vec3 wp) {
    vec3 d = wp - v.cam.xyz; float dist = length(d);
    float f = 1.0 - exp(-dist * v.fogc.w);
    vec3 fc = skyColor(normalize(vec3(d.x, max(d.y, 0.0) * 0.3, d.z)));
    return mix(col, fc, clamp(f, 0.0, 1.0));
}
