#version 450
// One instance per player cylinder, no vertex buffer: 16 side quads (96 verts) + top and bottom caps (16 tris each).
// Faces turned away from the camera collapse off-screen, so a cylinder never draws its back over its front and
// no depth buffer is needed (the CPU sorts instances back to front).
layout(location = 0) out vec4 vcol;
layout(std140, set = 0, binding = 0) uniform U {
  vec4 eye, rt, up, fw;
  vec4 proj;
  vec4 cyl[8];   // xyz foot centre, w 2 = being hit
} u;
const int SEG = 16;
const float R = 0.5, H = 1.8, STEP = 6.2831853 / 16.0;
const vec3 L = vec3(0.4472, 0.7746, 0.4472);

void main() {
  vec4 C = u.cyl[gl_InstanceIndex];
  vec3 c = C.xyz;
  int v = gl_VertexIndex;
  vec3 p, n;
  bool vis;
  if (v < SEG * 6) {
    int face = v / 6, k = v % 6;
    int corner = k == 0 ? 0 : k == 1 ? 1 : k == 2 ? 2 : k == 3 ? 0 : k == 4 ? 2 : 3;
    float am = (float(face) + 0.5) * STEP;
    vec2 nm = vec2(sin(am), cos(am));
    vis = dot(nm, u.eye.xz - c.xz) > R * cos(STEP * 0.5);
    float a = float(face + ((corner == 1 || corner == 2) ? 1 : 0)) * STEP;
    vec2 dir = vec2(sin(a), cos(a));
    p = c + vec3(dir.x * R, (corner >= 2) ? H : 0.0, dir.y * R);
    n = vec3(dir.x, 0.0, dir.y);
  } else {
    int w = v - SEG * 6;
    int cap = w / (SEG * 3), tri = (w % (SEG * 3)) / 3, k = w % 3;
    float y = cap == 0 ? H : 0.0;
    vis = cap == 0 ? u.eye.y > c.y + H : u.eye.y < c.y;
    float a = float(tri + (k == 2 ? 1 : 0)) * STEP;
    p = c + (k == 0 ? vec3(0.0, y, 0.0) : vec3(sin(a) * R, y, cos(a) * R));
    n = vec3(0.0, cap == 0 ? 1.0 : -1.0, 0.0);
  }
  vec3 col = vec3(0.86, 1.0, 0.27) * (0.42 + 0.58 * max(dot(n, L), 0.0));
  if (C.w > 1.5) col = mix(col, vec3(1.0), 0.45);
  vcol = vec4(col, 1.0);
  if (!vis) { gl_Position = vec4(-2.0, -2.0, 0.0, 1.0); return; }
  vec3 d = p - u.eye.xyz;
  gl_Position = vec4(dot(d, u.rt.xyz) * u.proj.x, -dot(d, u.up.xyz) * u.proj.y, 0.02, dot(d, u.fw.xyz));
}
