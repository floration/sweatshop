// a box drawn as one instance: 36 vertices made from gl_VertexIndex, the same corners and faces the CPU used to emit
layout(location=0) in vec4 ic; layout(location=1) in vec4 ir0; layout(location=2) in vec4 ir1; layout(location=3) in vec4 ir2; layout(location=4) in vec4 icol; layout(location=5) in vec4 iab;
void boxCorner(out vec3 L, out vec3 nl, out int face, out vec3 h) {
    const int ix[6] = int[6](0, 1, 2, 0, 2, 3); const float si[4] = float[4](-1.0, 1.0, 1.0, -1.0), sj[4] = float[4](-1.0, -1.0, 1.0, 1.0);
    int vi = gl_VertexIndex, f = vi / 6, k = f / 2, q = ix[vi % 6]; float s = (f % 2) == 0 ? -1.0 : 1.0;
    int i = (k + 1) % 3, j = (k + 2) % 3; h = vec3(ir0.w, ir1.w, ir2.w);
    L = vec3(0.0); L[k] = s * h[k]; L[i] = si[q] * h[i]; L[j] = sj[q] * h[j];
    nl = vec3(0.0); nl[k] = s; face = k;
}
mat3 boxRot() { return mat3(ir0.xyz, ir1.xyz, ir2.xyz); }
