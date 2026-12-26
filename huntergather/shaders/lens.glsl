// The tilt shift lens: how far out of focus each point is. u.dof: distance in focus, largest blur in pixels, picture width, height
layout(set = 0, binding = 6) uniform sampler2D sharpTex;
layout(set = 0, binding = 7) uniform sampler2D depthTex;
layout(set = 0, binding = 8) uniform sampler2D softTex;
const float ZN = 0.15, ZF = 1400.0;
float depthAt(vec2 px) {      // px in full size pixels. Water writes no depth, so the sea is put back in here
    vec2 q = px / u.dof.zw * 2.0 - 1.0; float d = texelFetch(depthTex, ivec2(px), 0).r, z = min(ZF, ZN * ZF / (ZF - ZN) / max(ZF / (ZF - ZN) - d, 1e-7));
    float down = u.camF.y + q.x * u.camR.w * u.camR.y - q.y * u.camU.w * u.camU.y; if (u.camF.w < 0.5 && down < -1e-4) z = min(z, (WL - u.cam.y) / down); return z;
}
float blurAt(float z, vec2 px) {      // radius in pixels, below zero in front of the focus
    float f = u.dof.x, far = 1.0 - f * 1.18 / z, close = f * 0.84 / z - 1.0, y = abs(px.y / u.dof.w * 2.0 - 1.0);
    float a = clamp(max(far, close) * 1.7, 0.0, 1.0) * (1.0 - 0.84 * smoothstep(45.0, 150.0, z)); /* the horizon is less blurred, or one could not tell the ships apart */ a = max(a, 0.45 * smoothstep(0.55, 1.05, y));      // the strips along the top and bottom that the tilted lens leaves soft
    if (z < f && u.who.w > 0.0) {   // the rim of the peephole stays crisp, however close to the camera it is
        vec3 c = u.who.xyz + vec3(0, 0.80, 0) - u.cam.xyz; float w = dot(c, u.camF.xyz); vec2 q = px / u.dof.zw * 2.0 - 1.0, m = vec2(dot(c, u.camR.xyz), dot(c, u.camU.xyz)) - vec2(q.x * u.camR.w, -q.y * u.camU.w) * w; a *= smoothstep(1.35, 2.1, length(m) / u.who.w); }
    return (z < f ? -a : a) * u.dof.y;
}
