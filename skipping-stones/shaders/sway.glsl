// How the wind moves what grows. The same gusts that roughen the water, so the trees tell what the lake is about to do. U.csm.w: wind, m/s.
vec3 sway(vec3 w, vec3 root, float much) {
  if (much <= 0.) return vec3(0.); float t = U.cam.w, s = .10 + U.csm.w * .16, g = .55 + .45 * sin(dot(root.xz - U.wind.xy * U.wind.z, U.wind.xy) * .13 + root.x * .21), a = sin(t * 1.3 + root.x * .7 + root.z * .9), b = sin(t * 5.1 + w.x * 2.1 + w.y * 1.7 + root.z);
  vec2 d = U.wind.xy * (g * s * .55 + a * s * .25) + vec2(U.wind.y, -U.wind.x) * a * s * .12; return vec3(d.x, 0., d.y) * much * much * .9 + vec3(b, b * .6, -b) * much * s * .045;
}
