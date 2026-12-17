#version 450
// Colour grading, applied to the finished 3D frame before the HUD is drawn over it (F1 debug menu).
//   p0 = exposure (multiplier), contrast, saturation, vignette
//   p1 = white balance rgb (temperature + tint), lift (shadows)
//   p2 = gamma (midtones), gain (highlights), split-tone amount, -
//   p3 = split-tone shadow colour, p4 = split-tone highlight colour
layout(push_constant) uniform PC { vec4 p0; vec4 p1; vec4 p2; vec4 p3; vec4 p4; vec4 p5; vec4 p6; vec4 p7; } pc;
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 o;
void main() {
  vec3 c = texture(scene, vUV).rgb;
  c *= pc.p0.x;                                   // exposure
  c *= pc.p1.rgb;                                 // temperature / tint
  c = c * pc.p2.y + pc.p1.w * (1.0 - c);          // gain (highlights) and lift (shadows)
  c = pow(max(c, vec3(0.0)), vec3(pc.p2.x));      // gamma (midtones)
  c = (c - 0.5) * pc.p0.y + 0.5;                  // contrast around middle grey
  float l = dot(c, vec3(0.2126, 0.7152, 0.0722));
  c = mix(vec3(l), c, pc.p0.z);                   // saturation
  float L = clamp(l, 0.0, 1.0);                   // split toning: tint shadows and highlights separately
  c += pc.p2.z * ((1.0 - L) * (1.0 - L) * (pc.p3.rgb - 0.5) + L * L * (pc.p4.rgb - 0.5)) * 0.6;
  vec2 q = (vUV - 0.5) * vec2(1.25, 1.0);         // vignette
  c *= 1.0 - pc.p0.w * smoothstep(0.2, 0.85, length(q) * 1.2);
  o = vec4(clamp(c, 0.0, 1.0), 1.0);
}
