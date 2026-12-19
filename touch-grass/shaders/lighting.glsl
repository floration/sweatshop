// Stages 1-3 of the pipeline, shared by every scene shader.
//   1 Geometry & Material: the shader builds a Surface (what the thing is made of at this pixel).
//   2 Physically based lighting: directLight() - the sun.
//   3 Global illumination & reflections: indirectLight() - for now a sky hemisphere and a sky reflection.
// shadeScene() runs 2 -> 3 -> 4 (atmosphere) and returns HDR radiance for the scene buffer.
// Units: the sun is u.sunDir.w, sky light u.sunCol.w; values are linear and unbounded (stage 9 exposes them).

struct Surface {
  vec3 albedo;
  vec3 N;          // shading normal, facing the viewer's side
  float rough;     // perceptual roughness 0..1
  float metal;
  float ao;        // occlusion of sky / indirect light
  float shadow;    // occlusion of the sun (until there are shadow maps)
  float wrap;      // wrapped diffuse for thin things (0 = plain Lambert)
  float trans;     // light through the surface from behind (thin translucency)
  vec3 transTint;
  float spec;      // specular scale
};

Surface surfaceDefault(vec3 albedo, vec3 N) {
  Surface s;
  s.albedo = albedo; s.N = N; s.rough = 0.6; s.metal = 0.0; s.ao = 1.0; s.shadow = 1.0;
  s.wrap = 0.0; s.trans = 0.0; s.transTint = vec3(1.0); s.spec = 1.0;
  return s;
}

float D_GGX(float nh, float rough) {
  float a = rough * rough, a2 = a * a;
  float d = nh * nh * (a2 - 1.0) + 1.0;
  return a2 / (3.14159 * d * d);
}
vec3 F_Schlick(vec3 f0, float vh) { return f0 + (1.0 - f0) * pow(1.0 - vh, 5.0); }

// ---- Stage 2: physically based lighting -------------------------------------------------------------------------
// Later: shadow maps / contact shadows feed s.shadow, more light types, proper visibility term.
vec3 directLight(Surface s, vec3 P, vec3 V) {
  vec3 L = u.sunDir.xyz;
  vec3 sun = u.sunCol.rgb * u.sunDir.w;
  float nl = dot(s.N, L);
  float diff = max((nl + s.wrap) / (1.0 + s.wrap), 0.0);
  float tr = s.trans * (max(-nl, 0.0) * 0.6 + 0.6 * pow(max(dot(V, -L), 0.0), 4.0));
  vec3 H = normalize(L + V);
  vec3 f0 = mix(vec3(0.04), s.albedo, s.metal);
  vec3 spec = D_GGX(max(dot(s.N, H), 0.0), max(s.rough, 0.05)) * F_Schlick(f0, max(dot(H, V), 0.0)) * max(nl, 0.0) * s.spec;
  vec3 dif = s.albedo * (1.0 - s.metal) * (diff + tr * s.transTint);
  return (dif + spec) * sun * s.shadow;
}

// ---- Stage 3: global illumination & reflections -----------------------------------------------------------------
// For now: sky light from a hemisphere gradient, and the sky reflected (fading with roughness).
// Later: irradiance probes / SH, screen-space or ray-traced reflections and GI, specular occlusion.
vec3 indirectLight(Surface s, vec3 P, vec3 V) {
  vec3 amb = u.sky0.x > 0.5 ? overcast(skyAmbient(s.N.y)) * u.sky0.w                       // physical sky light
                            : mix(BELOW, ZENITH * 1.3 + HORIZON * 0.3, s.N.y * 0.5 + 0.5) * u.sunCol.w;
  vec3 R = reflect(-V, s.N);
  vec3 f0 = mix(vec3(0.04), s.albedo, s.metal);
  vec3 F = F_Schlick(f0, max(dot(s.N, V), 0.0));
  float gloss = (1.0 - s.rough) * (1.0 - s.rough);
  vec3 env = skyColor(R) * F * gloss * u.tr.w;
  return (s.albedo * (1.0 - s.metal) * amb + env * s.spec) * s.ao;
}

vec3 shadeScene(Surface s, vec3 P) {
  vec3 V = normalize(u.camPos.xyz - P);
  vec3 c = directLight(s, P, V) + indirectLight(s, P, V);
  return atmosphere(c, P);
}
