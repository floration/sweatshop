#version 450
// Every object is a handful of primitive parts. One instance = one part: a 3x4 transform (camera-relative), a colour and a
// kind (0 toy, 1 ground, 2 blob shadow, 3 the ball). par.x > 0 draws the cartoon outline: the hull pushed out along the
// rounded normal, then pushed back along the view ray so it only shows around the silhouette.
layout(location = 0) in vec3 inP;
layout(location = 1) in vec3 inN;
layout(location = 2) in vec3 inO;
layout(location = 3) in vec4 r0;
layout(location = 4) in vec4 r1;
layout(location = 5) in vec4 r2;
layout(location = 6) in vec4 col;
layout(location = 7) in vec4 prm;
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 par; } pc;
layout(location = 0) out vec3 vW;
layout(location = 1) out vec3 vN;
layout(location = 2) out vec4 vC;
layout(location = 3) out vec4 vP;
layout(location = 4) out vec3 vL;
layout(location = 5) out vec2 vS;

void main() {
    vec4 p = vec4(inP, 1.0);
    vec3 w = vec3(dot(r0, p), dot(r1, p), dot(r2, p));
    vec3 c0 = vec3(r0.x, r1.x, r2.x), c1 = vec3(r0.y, r1.y, r2.y), c2 = vec3(r0.z, r1.z, r2.z);
    vec3 n = c0 * (inN.x / max(dot(c0, c0), 1e-20)) + c1 * (inN.y / max(dot(c1, c1), 1e-20)) + c2 * (inN.z / max(dot(c2, c2), 1e-20));
    if (pc.par.x > 0.0) {
        vec3 o = c0 * inO.x + c1 * inO.y + c2 * inO.z;
        o = o / max(length(o), 1e-20);
        float d = length(w);
        float sz = max(max(length(c0), length(c1)), length(c2));
        float wd = min(d * pc.par.x, sz * 0.09);
        w += o * wd;
        w += (w / max(length(w), 1e-20)) * wd * 2.5;
    }
    // a little round world: everything drops away with the square of its distance from the camera (par.w = 1/radius),
    // so the horizon is close and things rise over it as you roll toward them. The Mayor (kind 6) is exempt.
    if (prm.x < 5.5) {
        vec2 q = w.xz;
        float d2 = dot(q, q);
        w.y -= d2 * pc.par.w * 0.5;
        // tilt normals to match the bend
        n = n / max(length(n), 1e-20);
        n = normalize(n + vec3(q.x, 0.0, q.y) * pc.par.w * n.y);
    }
    vW = w; vN = n; vC = col; vP = prm; vL = inP; vS = vec2(length(c0), length(c2));
    gl_Position = pc.vp * vec4(w, 1.0);
}
