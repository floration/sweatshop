// Stages 1-3 of the pipeline, shared by every scene shader.
//   1 Geometry & Material: the shader builds a Surface (what the thing is made of at this pixel): the metallic /
//     roughness workflow (base colour, metalness, perceptual roughness), plus occlusion, emission, translucency and
//     subsurface scattering.
//   2 Physically based lighting: directLight() - the sun. GGX microfacet specular (Trowbridge-Reitz D, height
//     correlated Smith visibility, Schlick Fresnel) with multiple-scattering energy compensation; shadowed by the sun
//     shadow map (PCF / PCSS), screen-space contact shadows, the clouds and the glass pill.
//   3 Global illumination & reflections: indirectLight() - image based lighting from the captured sky (split sum),
//     screen-space GI (multi-bounce: it gathers last frame's lit scene, which already holds the previous bounce) and
//     screen-space reflections, with multi-bounce AO and specular occlusion.
// shadeScene() runs 2 -> 3 -> 4 (atmosphere) and returns HDR radiance for the scene buffer.
// Units: the sun is u.sunDir.w, sky light u.sunCol.w; values are linear and unbounded (stage 9 exposes them).
// The shadow map, history and GI passes are set up in src/shadows.h.

const float PILL_R = 0.35, PILL_H = 1.8;   // the players' capsule (main.cpp PR, PH)

struct Surface {
  vec3 albedo;     // base colour: diffuse albedo for dielectrics, specular colour (F0) for metals
  vec3 N;          // shading normal, facing the viewer's side
  float rough;     // perceptual roughness 0..1 (alpha = rough^2)
  float metal;     // metalness 0..1
  float ao;        // occlusion of sky / indirect light
  float shadow;    // extra occlusion of the sun the shadow map can't see (the lawn shading its own roots)
  float wrap;      // wrapped diffuse for thin things (0 = plain Lambert)
  float trans;     // light through the surface from behind (thin translucency)
  vec3 transTint;
  float spec;      // specular scale
  vec3 emissive;   // emitted radiance (lights the scene through the screen-space GI next frame)
  float sss;       // subsurface scattering 0..1 (thick translucent things: wax, jade, skin)
  vec3 sssMfp;     // mean free path per channel (m): how far light wanders inside before it's absorbed
  float thick;     // distance through the object toward the sun (m); < 0 = not known (no transmission)
  float thickShadow; // sun visibility where that light enters on the far side
  float contactK;  // how much contact shadows apply
  float giK;       // how much screen-space GI applies
};

Surface surfaceDefault(vec3 albedo, vec3 N) {
  Surface s;
  s.albedo = albedo; s.N = N; s.rough = 0.6; s.metal = 0.0; s.ao = 1.0; s.shadow = 1.0;
  s.wrap = 0.0; s.trans = 0.0; s.transTint = vec3(1.0); s.spec = 1.0;
  s.emissive = vec3(0.0); s.sss = 0.0; s.sssMfp = vec3(0.01); s.thick = -1.0; s.thickShadow = 1.0;
  s.contactK = 1.0; s.giK = 1.0;
  return s;
}

// ---- geometry helpers ---------------------------------------------------------------------------------------------
// Ray vs capsule (segment pa-pb, radius r), the nearest hit in front or -1 (Inigo Quilez).
float capIntersect(vec3 ro, vec3 rd, vec3 pa, vec3 pb, float r) {
  vec3 ba = pb - pa, oa = ro - pa;
  float baba = dot(ba, ba), bard = dot(ba, rd), baoa = dot(ba, oa), rdoa = dot(rd, oa), oaoa = dot(oa, oa);
  float a = baba - bard * bard, b = baba * rdoa - baoa * bard, c = baba * oaoa - baoa * baoa - r * r * baba;
  float h = b * b - a * c;
  if (h >= 0.0) {
    float t = (-b - sqrt(h)) / a;
    float y = baoa + t * bard;
    if (y > 0.0 && y < baba) return t;
    vec3 oc = y <= 0.0 ? oa : ro - pb;
    b = dot(rd, oc); c = dot(oc, oc) - r * r; h = b * b - c;
    if (h > 0.0) return -b - sqrt(h);
  }
  return -1.0;
}
// From a point inside (or on) the capsule: distance along rd to where the ray leaves it.
float capExit(vec3 ro, vec3 rd, vec3 pa, vec3 pb, float r) {
  const float FAR = 8.0;
  float t = capIntersect(ro + rd * FAR, -rd, pa, pb, r);
  return t < 0.0 ? 0.0 : max(FAR - t, 0.0);
}
vec3 capNormal(vec3 p, vec3 pa, vec3 pb, float r) {
  vec3 ba = pb - pa, q = p - pa;
  float h = clamp(dot(q, ba) / dot(ba, ba), 0.0, 1.0);
  return (q - h * ba) / r;
}
// Closest distance between a ray and a segment (for antialiased analytic silhouettes).
float raySegDist(vec3 ro, vec3 rd, vec3 pa, vec3 pb) {
  vec3 ba = pb - pa, oa = ro - pa;
  float bb = dot(ba, ba), bd = dot(ba, rd), bo = dot(ba, oa), dd = dot(rd, oa);
  float den = bb - bd * bd;
  float s = den > 1e-6 ? clamp((bo - bd * dd) / den, 0.0, 1.0) : 0.0;   // along the segment
  vec3 q = pa + ba * s;
  float t = max(dot(q - ro, rd), 0.0);
  vec3 p = ro + rd * t;
  float s2 = clamp(dot(p - pa, ba) / bb, 0.0, 1.0);
  return length(p - (pa + ba * s2));
}

// Interleaved gradient noise (Jimenez 2014): a per-pixel dither that's stable on screen.
float ign(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }
const vec2 POISSON[16] = vec2[](
  vec2(-0.94201624, -0.39906216), vec2(0.94558609, -0.76890725), vec2(-0.09418410, -0.92938870), vec2(0.34495938, 0.29387760),
  vec2(-0.91588581, 0.45771432), vec2(-0.81544232, -0.87912464), vec2(-0.38277543, 0.27676845), vec2(0.97484398, 0.75648379),
  vec2(0.44323325, -0.97511554), vec2(0.53742981, -0.47373420), vec2(-0.26496911, -0.41893023), vec2(0.79197514, 0.19090188),
  vec2(-0.24188840, 0.99706507), vec2(-0.81409955, 0.91437590), vec2(0.19984126, 0.78641367), vec2(0.14383161, -0.14100790));

// Last frame's scene, for anything reprojected (contact shadows, reflections, GI): a world point -> history uv and
// its view depth then. Static things land exactly; moving ones lag a frame.
bool histProject(vec3 Q, out vec2 uv, out float z) {
  vec4 c = u.prevViewProj * vec4(Q, 1.0);
  z = c.w;
  if (c.w < 0.05) return false;
  uv = warpNdc(c.xy / c.w) * 0.5 + 0.5;
  return uv.x > 0.0 && uv.y > 0.0 && uv.x < 1.0 && uv.y < 1.0;
}
float histDepth(vec2 uv) { return texelFetch(sceneHist, clamp(ivec2(uv * u.ss1.zw), ivec2(0), ivec2(u.ss1.zw) - 1), 0).a; }

// ---- debug views (light_debug) ---------------------------------------------------------------------------------
float dbgSun = 1.0, dbgContact = 1.0, dbgTexel = 0.0;
vec3 dbgGI = vec3(0.0), dbgSSR = vec3(0.0), dbgDirect = vec3(0.0), dbgIndirect = vec3(0.0), dbgTrans = vec3(0.0), dbgAO = vec3(1.0);

// ---- shadows ----------------------------------------------------------------------------------------------------
// Sun shadow map, 0 = shadowed. Normal offset against acne (more at grazing light), then:
//   filter 0  one hardware 2x2 compare
//   filter 1  PCF: Poisson disc of compares, rotated per pixel
//   filter 2  PCSS (Fernando 2005): the average blocker depth sets the penumbra from the sun's real angular size
//             (x shadow_softness), so contact points are sharp and long shadows soften. Never narrower than PCF.
float sunShadowMap(vec3 P, vec3 N, float nl) {
  if (u.shd0.x < 0.5) return 1.0;
  float texel = u.shd0.y, half_ = u.shd1.y, range = u.shd1.z;
  vec3 L = u.sunDir.xyz;
  vec3 No = nl >= 0.0 ? N : -N;
  vec3 Po = P + No * texel * u.shd1.x * (0.6 + 1.4 * (1.0 - abs(nl))) + L * texel * 0.5;
  vec4 c = u.shadowVP * vec4(Po, 1.0);
  vec2 uv = c.xy * 0.5 + 0.5;
  float e = max(abs(c.x), abs(c.y));
  if (e >= 1.0) return 1.0;
  float fade = smoothstep(0.85, 1.0, e);   // the map's edge fades out instead of cutting off
  float ref = c.z + 0.015 / (2.0 * range);
  int mode = int(u.shd0.z + 0.5), taps = int(u.shd1.w);
  float tuv = 1.0 / float(textureSize(sunShadowRaw, 0).x);
  dbgTexel = mod(floor(uv.x / tuv) + floor(uv.y / tuv), 2.0);
  float vis;
  if (mode == 0) vis = texture(sunShadowCmp, vec3(uv, ref));
  else {
    float rot = ign(gl_FragCoord.xy) * 6.2831853;
    mat2 R = mat2(cos(rot), sin(rot), -sin(rot), cos(rot));
    float radius = 1.5 * tuv;
    if (mode == 2) {   // blocker search over the widest penumbra a 4 m occluder could cast
      float search = max(4.0 * u.shd0.w / (2.0 * half_), 2.0 * tuv);
      float bsum = 0.0, bn = 0.0;
      for (int i = 0; i < 8; i++) {
        float z = textureLod(sunShadowRaw, uv + R * POISSON[i * 2] * search, 0.0).r;
        if (z > ref) { bsum += z; bn += 1.0; }
      }
      if (bn < 0.5) return 1.0;   // nothing between this point and the sun
      float dist = (bsum / bn - c.z) * 2.0 * range;   // metres from the blocker to here, toward the sun
      radius = max(radius, dist * u.shd0.w / (2.0 * half_));
    }
    float acc = 0.0;
    for (int i = 0; i < 16; i++) {
      if (i >= taps) break;
      acc += texture(sunShadowCmp, vec3(uv + R * POISSON[i] * radius, ref));
    }
    vis = acc / float(min(taps, 16));
  }
  return mix(vis, 1.0, fade);
}
// Screen-space contact shadows: march toward the sun through last frame's depth for the small occluders the map
// is too coarse for (a blade on a pill's foot, a pill's edge on the soil). Only thin occluders count (a thickness
// test), so it can't paint shadows where the map says there's light behind a big object.
float contactShadow(vec3 P, vec3 N) {
  if (u.shd2.x < 0.5 || u.ss1.y < 0.5) return 1.0;
  vec3 L = u.sunDir.xyz;
  float len = u.shd2.y;
  int n = int(u.shd2.z);
  float j = ign(gl_FragCoord.xy + 17.0);
  vec3 P0 = P + N * 0.01;
  float camD = length(P - u.camPos.xyz);
  float bias = 0.015 + camD * 0.004;
  for (int i = 0; i < 32; i++) {
    if (i >= n) break;
    float t = len * (float(i) + j) / float(n);
    vec2 uv; float z;
    if (!histProject(P0 + L * t, uv, z)) break;
    float dz = z - histDepth(uv);
    if (dz > bias && dz < max(0.2, t * 2.0)) {
      vec2 e = min(uv, 1.0 - uv);
      return mix(1.0, 0.0, smoothstep(0.0, 0.05, min(e.x, e.y)) * (1.0 - smoothstep(25.0, 40.0, camD)) * (1.0 - t / len * 0.5));
    }
  }
  return 1.0;
}
// The glass pill's coloured shadow (analytic: its capsule against the ray to the sun, Beer-Lambert through it).
vec3 glassShadow(vec3 P) {
  if (u.glassP.w < 0.5) return vec3(1.0);
  vec3 L = u.sunDir.xyz, f = u.glassP.xyz;
  vec3 pa = f + vec3(0.0, PILL_R, 0.0), pb = f + vec3(0.0, PILL_H - PILL_R, 0.0);
  float t0 = capIntersect(P, L, pa, pb, PILL_R);
  if (t0 < 0.0) return vec3(1.0);
  float th = capExit(P + L * (t0 + 1e-3), L, pa, pb, PILL_R);
  return 0.92 * exp(-u.mat1.w * th * (vec3(1.0) - vec3(0.55, 0.85, 0.75)));   // two surfaces' reflection loss, green glass
}

// ---- the BRDF -----------------------------------------------------------------------------------------------------
float D_GGX(float nh, float rough) {
  float a = rough * rough, a2 = a * a;
  float d = nh * nh * (a2 - 1.0) + 1.0;
  return a2 / (3.14159 * d * d);
}
// The sun is a disc, not a point (cld5.x = its angular radius): its highlight on smooth surfaces is widened like a
// sphere light (Karis 2013: alpha' = alpha + radius / 2, energy renormalised by (alpha / alpha')^2), which also
// keeps tiny glints from flickering.
float D_GGXsun(float nh, float rough) {
  float a = rough * rough, a2s = clamp(a + 0.5 * u.cld5.x, 0.0, 1.0);
  float aa = a2s * a2s, d = nh * nh * (aa - 1.0) + 1.0;
  return aa / (3.14159 * d * d) * (a / a2s) * (a / a2s);
}
// Height-correlated Smith masking-shadowing, folded with the 1 / (4 nl nv) of the microfacet BRDF (Heitz 2014).
float V_SmithGGX(float nv, float nl, float rough) {
  float a = rough * rough, a2 = a * a;
  float gv = nl * sqrt(nv * nv * (1.0 - a2) + a2), gl = nv * sqrt(nl * nl * (1.0 - a2) + a2);
  return 0.5 / max(gv + gl, 1e-5);
}
vec3 F_Schlick(vec3 f0, float vh) { return f0 + (1.0 - f0) * pow(1.0 - vh, 5.0); }
// Single-scattering GGX loses the light that bounces between microfacets (up to ~60% on rough metal). Compensate
// with the directional albedo from the split-sum table: x (1 + F0 (1 / Ess - 1)) (Fdez-Aguera 2019, Turquin 2019).
vec3 energyComp(vec3 f0, float rough, float nv) {
  if (u.brdf0.x < 0.5) return vec3(1.0);
  vec2 ab = envBRDFab(rough, nv);
  return 1.0 + f0 * (1.0 / max(ab.x + ab.y, 0.05) - 1.0);
}
vec3 multiBounceAO(float ao, vec3 albedo) {   // Jimenez 2016: light bouncing inside the occluded crevice comes back
  vec3 a = 2.0404 * albedo - 0.3324, b = -4.7951 * albedo + 0.6417, c = 2.7552 * albedo + 0.6903;
  return max(vec3(ao), ((ao * a + b) * ao + c) * ao);
}
float specOcclusion(float nv, float ao, float rough) {   // Lagarde 2014
  return clamp(pow(nv + ao, exp2(-16.0 * rough - 1.0)) - 1.0 + ao, 0.0, 1.0);
}

// ---- Stage 2: physically based lighting -------------------------------------------------------------------------
vec3 directLight(Surface s, vec3 P, vec3 V) {
  vec3 L = u.sunDir.xyz;
  vec3 sun = u.sunCol.rgb * u.sunDir.w * cloudShadow(P) * glassShadow(P);
  float nl = dot(s.N, L), nv = max(dot(s.N, V), 1e-4), nlc = max(nl, 0.0);
  float map = sunShadowMap(P, s.N, nl);
  float contact = mix(1.0, contactShadow(P, s.N), s.contactK);
  float vis = s.shadow * map * contact;
  dbgSun = vis * cloudShadow(P); dbgContact = contact;
  vec3 H = normalize(L + V);
  float nh = max(dot(s.N, H), 0.0), vh = max(dot(H, V), 0.0);
  float r = max(s.rough, 0.045);
  vec3 f0 = mix(vec3(0.04), s.albedo, s.metal);
  vec3 F = F_Schlick(f0, vh);
  float Dm = u.sky0.x > 0.5 ? D_GGXsun(nh, r) : D_GGX(nh, r);
  vec3 spec = Dm * V_SmithGGX(nv, nlc, r) * F * energyComp(f0, r, nv) * nlc * s.spec;
  // diffuse: Lambert (wrapped for thin cards); with subsurface scattering an energy-conserving wrap per channel,
  // wider where light travels further inside (red in skin and wax), which is what softens the terminator
  vec3 kd = s.albedo * (1.0 - s.metal) * (1.0 - F);
  vec3 dif;
  if (s.sss > 0.0) {
    vec3 w = s.sss * clamp(s.sssMfp / 0.03, 0.0, 1.5);
    dif = kd * clamp((nl + w) / ((1.0 + w) * (1.0 + w)), 0.0, 1.0);
  } else dif = kd * max((nl + s.wrap) / (1.0 + s.wrap), 0.0);
  // thin translucency (blades): light through the card from behind, forward scattered
  float tr = s.trans * (max(-nl, 0.0) * 0.6 + 0.6 * pow(max(dot(V, -L), 0.0), 4.0));
  dif += s.albedo * (1.0 - s.metal) * tr * s.transTint;
  vec3 c = (dif + spec) * sun * vis;
  // thick transmission: light that entered on the far side and crossed the body (Beer-Lambert per channel),
  // shadowed where it went in, not here (here the object is its own occluder)
  if (s.sss > 0.0 && s.thick >= 0.0) {
    vec3 T = exp(-s.thick / max(s.sssMfp, vec3(1e-4)));
    float ph = 0.25 + 0.75 * pow(max(dot(V, -L), 0.0), 3.0);
    vec3 t = s.albedo * T * ph * s.sss * max(0.3 - nl, 0.0) * s.thickShadow;
    dbgTrans = t * sun;
    c += t * sun;
  }
  dbgDirect = c;
  return c;
}

// ---- Stage 3: global illumination & reflections -----------------------------------------------------------------
// Screen-space reflections against last frame's scene: a world-space march along R, each step projected into the
// history; a hit is refined by bisection. Fades with roughness (the history isn't blurred), toward the screen edges
// and with distance, falling back to the IBL reflection.
vec4 ssrTrace(vec3 P, vec3 N, vec3 R, float rough) {
  if (u.ss0.x < 0.5 || u.ss1.y < 0.5 || rough > u.ss0.y) return vec4(0.0);
  int n = int(u.ss0.z);
  float maxD = u.ss1.x, j = ign(gl_FragCoord.xy + 3.0);
  vec3 P0 = P + N * 0.02;
  float tPrev = 0.0;
  for (int i = 1; i <= 64; i++) {
    if (i > n) break;
    float f = (float(i) - 1.0 + j) / float(n);
    float t = maxD * f * f + 0.03;
    vec2 uv; float z;
    if (!histProject(P0 + R * t, uv, z)) break;
    float dz = z - histDepth(uv);
    if (dz > 0.0 && dz < u.ss0.w + (t - tPrev)) {
      float a = tPrev, b = t;
      for (int k = 0; k < 5; k++) {
        float m = (a + b) * 0.5;
        vec2 uv2; float z2;
        if (histProject(P0 + R * m, uv2, z2) && z2 > histDepth(uv2)) { b = m; uv = uv2; } else a = m;
      }
      if (histDepth(uv) > 5e4) return vec4(0.0);   // the sky: the IBL has it (with the clouds)
      vec2 e = min(uv, 1.0 - uv);
      float w = smoothstep(0.0, 0.08, min(e.x, e.y)) * (1.0 - smoothstep(u.ss0.y * 0.5, u.ss0.y, rough)) * (1.0 - smoothstep(0.7, 1.0, b / maxD));
      return vec4(texture(sceneHist, uv).rgb, w);
    }
    tPrev = t;
  }
  return vec4(0.0);
}
// Screen-space GI from last frame (gi.frag): light bounced off what's around minus the sky it hides.
vec3 giAt(vec3 P) {
  if (u.gi0.x < 0.5 || u.ss1.y < 0.5) return vec3(0.0);
  vec2 uv; float z;
  if (!histProject(P, uv, z)) return vec3(0.0);
  vec4 g = texture(giTex, uv);
  return abs(g.a - z) < 0.08 * z + 0.1 ? g.rgb : vec3(0.0);
}
vec3 indirectLight(Surface s, vec3 P, vec3 V) {
  vec3 R = reflect(-V, s.N);
  float nv = max(dot(s.N, V), 1e-3);
  vec3 f0 = mix(vec3(0.04), s.albedo, s.metal);
  // split-sum specular weight, with multiple scattering (Fdez-Aguera 2019): the diffuse gets what's left
  vec2 ab = envBRDFab(s.rough, nv);
  vec3 FssEss = f0 * ab.x + ab.y, specW = FssEss, kd = vec3(1.0 - s.metal);
  if (u.brdf0.x > 0.5) {
    float Ess = ab.x + ab.y, Ems = 1.0 - Ess;
    vec3 Favg = f0 + (1.0 - f0) / 21.0;
    vec3 Fms = FssEss * Favg / (1.0 - Ems * Favg);
    specW = FssEss + Fms * Ems;
    kd *= 1.0 - specW;
  }
  vec3 aoD = u.brdf0.z > 0.5 ? multiBounceAO(s.ao, s.albedo) : vec3(s.ao);
  float so = u.brdf0.y > 0.5 ? specOcclusion(nv, s.ao, s.rough) : s.ao;
  dbgAO = aoD;
  vec3 irr, env;
  if (u.cld5.y > 0.5) {   // image based lighting: the sky + clouds as they are this frame (ibl_*.frag)
    irr = iblDiffuse(s.N) * u.sky0.w;
    float horizon = clamp(1.0 + 1.2 * dot(R, s.N), 0.0, 1.0);   // reflections that would point into the surface
    env = iblSpecular(R, s.rough) * u.cld5.z * horizon * horizon;
  } else {
    irr = u.sky0.x > 0.5 ? overcast(skyAmbient(s.N.y)) * u.sky0.w
                         : mix(BELOW, ZENITH * 1.3 + HORIZON * 0.3, s.N.y * 0.5 + 0.5) * u.sunCol.w;
    float gloss = (1.0 - s.rough) * (1.0 - s.rough);
    env = skyColor(R) * gloss * u.tr.w;
  }
  vec3 gi = giAt(P) * s.giK;
  dbgGI = gi;
  irr = max(irr * aoD + gi, vec3(0.0));
  vec4 ssr = ssrTrace(P, s.N, R, s.rough);
  dbgSSR = ssr.rgb * ssr.a;
  env = mix(env, ssr.rgb, ssr.a);
  vec3 c = s.albedo * kd * irr + env * specW * so * s.spec;
  dbgIndirect = c;
  return c;
}

vec3 lightDebug(Surface s, int m) {
  float k = 0.5 / max(u.post0.x, 1e-6);   // shown as data: undo the exposure so 1 reads as mid grey
  if (m == 1) return s.albedo * k;
  if (m == 2) return (s.N * 0.5 + 0.5) * k;
  if (m == 3) return vec3(s.rough) * k;
  if (m == 4) return vec3(s.metal) * k;
  if (m == 5) return dbgAO * k;
  if (m == 6) return vec3(dbgSun) * k;
  if (m == 7) return vec3(dbgContact) * k;
  if (m == 8) return mix(vec3(dbgSun), vec3(dbgTexel, 0.4, 1.0 - dbgTexel), 0.35) * k;
  if (m == 9) return max(dbgGI, 0.0) + vec3(max(-dbgGI.g, 0.0), 0.0, 0.0) * 4.0;   // bounce, red = occluded sky
  if (m == 10) return dbgSSR;
  if (m == 11) return dbgDirect;
  if (m == 12) return dbgIndirect;
  if (m == 13) return s.emissive + dbgTrans;
  return vec3(0.0);
}

// The on-camera flash (flash, flash_gn; src/look.h): a xenon point light 6 cm above the lens. Irradiance falls off
// with the square of the distance; u.opt1.z is it at 1 m, already divided by this frame's shutter time (a flash
// gives a fixed amount of light per picture, whatever the shutter, so the shutter only changes the ambient). The
// beam covers about the lens's view and fades past it. No shadow test: a flash beside the lens throws its shadows
// straight behind what it lights, where the camera doesn't see them.
vec3 flashLight(Surface s, vec3 P, vec3 V) {
  if (u.opt1.z <= 0.0) return vec3(0.0);
  vec3 Lv = u.camPos.xyz + u.camUp.xyz * 0.06 - P;
  float d2 = max(dot(Lv, Lv), 0.01);
  vec3 L = Lv * inversesqrt(d2);
  float nl = dot(s.N, L);
  if (nl <= 0.0 && s.trans <= 0.0) return vec3(0.0);
  float beam = smoothstep(0.25, 0.75, dot(-L, u.camFwd.xyz));
  vec3 E = vec3(1.0, 0.97, 0.94) * u.opt1.z / d2 * beam;
  vec3 H = normalize(L + V);
  float nlc = max(nl, 0.0), nv = max(dot(s.N, V), 1e-4), nh = max(dot(s.N, H), 0.0), vh = max(dot(H, V), 0.0);
  float r = max(s.rough, 0.045);
  vec3 f0 = mix(vec3(0.04), s.albedo, s.metal);
  vec3 F = F_Schlick(f0, vh);
  vec3 spec = D_GGX(nh, r) * V_SmithGGX(nv, nlc, r) * F * nlc * s.spec;
  vec3 dif = s.albedo * (1.0 - s.metal) * (1.0 - F) * max((nl + s.wrap) / (1.0 + s.wrap), 0.0);
  dif += s.albedo * (1.0 - s.metal) * s.trans * max(-nl, 0.0) * 0.6 * s.transTint;
  return (dif + spec) * E * sqrt(clamp(s.ao, 0.0, 1.0));   // crevices seen from the lens are only half hidden from a light beside it
}

vec3 shadeScene(Surface s, vec3 P) {
  vec3 V = normalize(u.camPos.xyz - P);
  vec3 c = directLight(s, P, V) + indirectLight(s, P, V) + s.emissive + flashLight(s, P, V);
  int dbg = int(u.brdf0.w + 0.5);
  if (dbg > 0) return lightDebug(s, dbg);
  return atmosphere(c, P);
}
