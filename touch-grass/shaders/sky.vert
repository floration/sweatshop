#version 450
// Fullscreen triangle at the far plane (depth 0 with reverse Z): only fills pixels nothing else covered.
layout(location = 0) out vec2 vNdc;
void main() {
  vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2) * 2.0 - 1.0;
  vNdc = p;
  gl_Position = vec4(p, 0.0, 1.0);
}
