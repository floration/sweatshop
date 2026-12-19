// Shared by every shader: the per-frame uniforms, hashing/noise, and the sky / atmosphere model.
//
// THE PIPELINE (see README.txt). Every frame goes through these stages, in this order:
//   1  Geometry & Material Rendering    scene pass: each scene shader fills a Surface        (lighting.glsl)
//   2  Physically Based Lighting        scene pass: directLight()                            (lighting.glsl)
//   3  Global Illumination & Reflections scene pass: indirectLight()                         (lighting.glsl)
//   4  Volumetrics & Atmospheric Effects scene pass: atmosphere(), skyColor()               (this file)
//   5  HDR Scene Buffer                 the G-buffer the post chain reads: RGBA16F radiance, RG16F velocity
//                                       (both MSAA resolved), D32 depth resolved to R32F linear depth
//   6  Camera Lens Simulation           post pass lens.frag
//   7  Optical Aberrations              post pass optics.frag
//   8  Sensor Simulation                post pass sensor.frag
//   9  Exposure & White Balance         post pass exposure.frag
//  10  Digital Image Processing         post pass dip.frag      (tone curve: HDR -> display)
//  11  Video Compression Simulation     post pass codec.frag
//  12  Color Grading & Output           final pass grade.frag -> swapchain, then the UI pass on top
// The passes and textures are wired by the render graph (src/rgraph.h); stages 6-11 can each be switched off
// (stage_* cvars) and a switched-off stage is not in the graph at all.
layout(set = 0, binding = 0) uniform U {
  mat4 viewProj;
  mat4 prevViewProj;  // last frame's, for motion vectors
  vec4 camPos;    // xyz, time (s)
  vec4 camRight;  // xyz, tan(half fov x)
  vec4 camUp;     // xyz, tan(half fov y)
  vec4 camFwd;    // xyz, frame number
  vec4 sunDir;    // xyz toward the sun, intensity
  vec4 sunCol;    // rgb, ambient
  vec4 fogP;      // density, screen w, screen h, player count
  vec4 gA;        // length, length variance, width, density
  vec4 gB;        // lod distance, lod min, far width boost, lean
  vec4 gC;        // mow, tint variance, patch, ao
  vec4 gD;        // translucency, spec, normal strength, roughness scale
  vec4 gE;        // blade select (-1 mix), brightness, tile size, field half size
  vec4 w0;        // wind dir x, wind dir z, strength, speed
  vec4 w1;        // wavelength, gust, gust scale, flutter
  vec4 tr;        // trample radius, trample strength, saturation, sky reflections
  vec4 players[8];// feet xyz, radius (0 = none)
  vec4 post0;     // stage 9:  exposure (linear multiplier), white balance gain r, g, b
  vec4 post1;     // stage 12: contrast, saturation, 0, 0
  vec4 post2;     // stages 6-8 (reserved)
  vec4 post3;     // stages 10-11 (reserved)
  vec4 tm;        // last frame's time (s), frame dt, grass wind in velocity (0/1), near plane (m)
  vec4 dbg;       // show_buffer mode, velocity view scale, 0, 0
  vec4 lens0;     // stage 6 (see src/lens.h): projection, focal length (half-widths), k1, k2
  vec4 lens1;     //   render tan(half fov) x, y, CA scale, taps
  vec4 lens2;     //   natural vignetting, optical vignetting, edge softness (px), debug view
  vec4 lens3;     //   max ray angle (rad), aspect (h / w), 0, 0
  vec4 sens0;     // stage 8 (see src/sensor.h): e- per scene unit, clip e-, DN per e-, ISO gain
  vec4 sens1;     //   temporal read noise e-, row noise e-, dark current e-, hot pixel e-
  vec4 sens2;     //   PRNU (fraction), DSNU e-, column FPN e-, hot pixel fraction
  vec4 sens3;     //   Bayer on, freeze temporal noise, debug view, debug gain
  vec4 cam0;      // camera (see src/camera.h): blur px per dioptre, focus (dioptres), max blur radius px, DoF res
  vec4 cam1;      //   motion blur (shutter time in frames), rolling readout (frames top to bottom), taps, camera_debug
  vec4 cam2;      //   AF zone in UV: x0, y0, x1, y1
  vec4 cam3;      //   output width, height, 0, 0
  vec4 dip0;      // stage 10 (see src/process.h): tone curve, scene 1.0 in 100 cd/m2, GT7 target in 100 cd/m2, knee
  vec4 dip1;      //   GT7 alpha, grey point, linear section, toe strength
  vec4 dip2;      //   bloom strength, halation strength, halation threshold, highlight desaturation
  vec4 dip3;      //   sharpen amount, radius px, coring, halo limit
  vec4 dip4;      //   debug view, bloom levels, exposure gain (for halation), bloom/halation on
  vec4 cod0;      // stage 11: quantiser scale, chroma mode, keyframe, bits
  vec4 cod1;      //   previous decoded frame valid, deblocking, debug view, 0
  vec4 grd0;      // stage 12: contrast, saturation, vibrance, dither
  vec4 grd1;      //   lift, gamma, gain, 0
  vec4 grd2;      //   shadow toning offset rgb
  vec4 grd3;      //   highlight toning offset rgb
  vec4 grd4;      //   warm/cool + tint gains rgb
  vec4 env0;      // environment (see src/env.h): rain, humidity, dust, extinction (1/m)
  vec4 env1;      //   sun position on screen (UV), sun on screen 0..1, phase function g
  vec4 env2;      //   drop flow this frame (whole map texels x, y), lens contamination on, frame dt
  vec4 env3;      //   drop spawn probability, evaporation /s, condensation /s (signed), dust deposit /s
  vec4 env4;      //   smudge, refraction, dirt defocus (map texels), reset the lens surface
  vec4 env5;      //   volumetric strength, light shafts, sky distance (m), lens dirt debug
  vec4 sky0;      // sky (see src/sky.h, sky_common.glsl): model (0 gradient, 1 physical), sky illuminance, mie g, ambient
  vec4 sky1;      //   rayleigh, mie, ozone density scales, ground albedo
  vec4 sky2;      //   observer altitude (km), multiple scattering, sun disc, debug view
  vec4 sky3;      //   sun transmittance to the camera rgb, sun disc radiance cap
  vec4 cld0;      // clouds (see src/clouds.h): coverage, extinction /m, base (m), top (m)
  vec4 cld1;      //   wind drift x, z (m), detail erosion, clouds on
  vec4 cld2;      //   shadow map centre x, z (m), extent (m), shadow strength
  vec4 cld3;      //   ground fog extinction /m, fog scale height (m), fog phase g, cloud history weight
  vec4 cld4;      //   march steps, light steps, max distance (m), cloud debug
  vec4 cld5;      //   sun angular radius (rad), IBL on, reflection strength, frame jitter 0..1
  vec4 sky4;      // sky: planet radius km, atmosphere thickness km, Rayleigh scale height km, Mie scale height km
  vec4 sky5;      //   ozone centre km, ozone half width km, Mie absorption fraction, night sky glow
  vec4 sky6;      //   sun limb darkening, stars, star twinkle, 0
  mat4 shadowVP;  // sun shadow map (src/shadows.h): world -> xy -1..1, z 0..1 (1 = toward the sun)
  vec4 shd0;      //   on, texel size (m), filter (0 hard, 1 PCF, 2 PCSS), penumbra angle (tan of the sun's radius x softness)
  vec4 shd1;      //   normal offset (texels), map half size (m), depth range (m), PCF taps
  vec4 shd2;      //   contact shadows on, length (m), steps, strength on grass
  vec4 ss0;       // screen space (src/shadows.h): SSR on, max roughness, steps, thickness (m)
  vec4 ss1;       //   SSR max distance (m), history valid, history w, history h
  vec4 gi0;       //   GI on, strength, occlusion, rays
  vec4 gi1;       //   steps, max distance (m), history weight, thickness (m)
  vec4 brdf0;     // shading: GGX multiscatter, specular occlusion, multi-bounce AO, light_debug view
  vec4 mat0;      // materials: pill roughness, pill metalness, pill SSS, pill emissive
  vec4 mat1;      //   SSS mean free path (m), glass IOR, glass roughness, glass absorption (1/m)
  vec4 glassP;    //   glass pill feet xyz, props on
  vec4 vol0;      // volumetric fog march: on, steps, distance (m), noise amount
  vec4 vol1;      //   noise size (m), noise drift (m/s), 0, 0
  vec4 opt0;      // optics extras (src/look.h): anamorphic squeeze, streak strength, Petzval swirl, sweet spot radius
  vec4 opt1;      //   sweet spot blur (px), CCD smear, flash: irradiance x m^2 (0 = off), sweet spot on
  vec4 lk0;       // stage 12 recording format (src/look.h): format, lines, frame aspect (0 = screen), interlace
  vec4 lk1;       //   luma TVL, chroma TVL, chroma delay (fraction of the width), tape noise sigma (encoded luma)
  vec4 lk2;       //   tracking, dropout chance per line per frame, grain, grain size (px)
  vec4 lk3;       //   gate weave x, y (px, this frame), flicker gain, gate corner radius
  vec4 lk4;       //   mono, palette, levels, dither
  vec4 lk5;       //   OSD style, recorded frame seed, split debug, OSD pixel size (px)
  vec4 osdL;      //   OSD string lengths: top left, top right, bottom left, bottom right
  vec4 osdS[8];   //   the 4 strings, 24 characters each, 3 per float (8 bits each)
  vec4 taa;       // TAA (src/video.h): this frame's sub-pixel jitter (scene NDC), unused, unused
} u;
// the physical sky's tables (persistent images, written by the sky passes before the scene)
layout(set = 0, binding = 4) uniform sampler2D skyTransLUT;   // transmittance (r, mu)
layout(set = 0, binding = 5) uniform sampler2D skyViewLUT;    // sky radiance from the camera, per direction
layout(set = 0, binding = 6) uniform sampler2D skyAmbLUT;     // sky light: x 0 facing down, 1 facing up
layout(set = 0, binding = 7) uniform sampler3D cloudNoise;    // tiling 64^3: Perlin-Worley, Worley x3 (src/clouds.h)
layout(set = 0, binding = 8) uniform sampler2D cloudShadowMap;// sunlight through the cloud layer around the camera
layout(set = 0, binding = 9) uniform sampler2DArray iblMap;   // equirect sky + clouds: 0 sharp, 1-4 GGX rough .25-1, 5 irradiance
layout(set = 0, binding = 10) uniform sampler2DShadow sunShadowCmp; // sun shadow map, hardware 2x2 compare (reverse: lit if ref >= map)
layout(set = 0, binding = 11) uniform sampler2D sunShadowRaw;       // the same depths, for the PCSS blocker search
layout(set = 0, binding = 12) uniform sampler2D sceneHist;          // last frame's HDR scene (rgb) + linear depth (a), half res
layout(set = 0, binding = 13) uniform sampler2D giTex;              // screen-space GI from last frame: bounce - occlusion (rgb), depth (a)

// The sun through the clouds at a world position (1 = clear).
float cloudShadow(vec3 P) {
  if (u.cld1.w < 0.5) return 1.0;
  vec2 uv = (P.xz - u.cld2.xy) / u.cld2.z + 0.5;
  float edge = 1.0 - smoothstep(0.45, 0.5, max(abs(uv.x - 0.5), abs(uv.y - 0.5)));   // fades to the average outside the map
  float t = texture(cloudShadowMap, uv).r;
  return mix(1.0, mix(texture(cloudShadowMap, vec2(0.5)).r, t, edge), u.cld2.w);
}
// Image based lighting from the captured sky (ibl_*.frag). Equirect: u = azimuth (atan(x, z)), v = elevation top->down.
vec2 iblUV(vec3 d) { return vec2(atan(d.x, d.z) * (0.5 / 3.14159265) + 0.5, acos(clamp(d.y, -1.0, 1.0)) / 3.14159265); }
vec3 iblSpecular(vec3 R, float rough) {
  float l = clamp(rough, 0.0, 1.0) * 4.0, l0 = floor(l);
  vec2 uv = iblUV(R);
  return mix(texture(iblMap, vec3(uv, l0)).rgb, texture(iblMap, vec3(uv, min(l0 + 1.0, 4.0))).rgb, l - l0);
}
vec3 iblDiffuse(vec3 N) { return texture(iblMap, vec3(iblUV(N), 5.0)).rgb; }   // cosine-weighted radiance (E / pi)
// Split-sum environment BRDF, analytic fit (Karis, "Physically Based Shading on Mobile")
vec2 envBRDFab(float rough, float nv) {   // scale and bias on F0: the GGX directional albedo is x + y
  const vec4 c0 = vec4(-1.0, -0.0275, -0.572, 0.022), c1 = vec4(1.0, 0.0425, 1.04, -0.04);
  vec4 r = rough * c0 + c1;
  float a004 = min(r.x * r.x, exp2(-9.28 * nv)) * r.x + r.y;
  return vec2(-1.04, 1.04) * a004 + r.zw;
}
vec3 envBRDF(vec3 f0, float rough, float nv) { vec2 AB = envBRDFab(rough, nv); return f0 * AB.x + AB.y; }

// Signed blur circle radius in output pixels for a view depth (metres): + nearer than focus, - farther.
float cocAt(float depth) { return clamp(u.cam0.x * (1.0 / max(depth, 0.01) - u.cam0.y), -u.cam0.z, u.cam0.z); }
// The same at a screen position: a Lensbaby's sweet spot adds blur that grows away from the middle of the frame
// whatever the depth (its tilted, uncorrected optics), so the depth of field passes blur it too.
float cocAtUV(vec2 uv, float depth) {
  float c = cocAt(depth);
  if (u.opt1.w < 0.5) return c;
  float r = length((uv - 0.5) * vec2(u.cam3.x / u.cam3.y, 1.0)) * 2.0;   // 1 = top/bottom edge
  float e = u.opt1.x * pow(smoothstep(u.opt0.w, u.opt0.w + 0.9, r), 1.5);
  return abs(c) >= e ? c : -e;   // counted as background blur: it doesn't spill over the sharp middle
}

// Velocity buffer convention: screen-space motion in UV units, current minus previous, so the pixel at uv was at
// uv - velocity last frame.
// ---- The scene render's projection. Rectilinear normally; with a fisheye lens it's angle space (src/lens.h):
// scene ndc = direction * ray angle / lens3.zw, so the pixels sit where the fisheye needs them instead of the
// middle being a few magnified pixels. viewProj stays rectilinear; these map between the two.
bool sceneWarped() { return u.lens3.z > 0.0; }
vec2 warpNdc(vec2 ndc) {   // rectilinear ndc -> scene render ndc
  if (!sceneWarped()) return ndc;
  vec2 t = ndc * vec2(u.camRight.w, u.camUp.w);
  float r = length(t);
  return r > 1e-7 ? t * (atan(r) / r) / u.lens3.zw : vec2(0.0);
}
// gl_Position for a world point (clip = viewProj * p). From the world position, so it's right on both sides of
// the camera plane.
// TAA: the scene render moves a fraction of a pixel every frame (a Halton pattern) so the history sees every
// part of each pixel. Only gl_Position moves: the motion vectors come from the unjittered positions.
vec4 jitterClip(vec4 c) { return vec4(c.xy + u.taa.xy * c.w, c.zw); }
vec4 sceneClip(vec3 p, vec4 clip) {
  if (!sceneWarped()) return clip;
  vec3 v = p - u.camPos.xyz;
  vec2 xy = vec2(dot(v, u.camRight.xyz), -dot(v, u.camUp.xyz));
  float r = length(xy);
  vec2 s = r > 1e-9 ? xy / r * atan(r, dot(v, u.camFwd.xyz)) / u.lens3.zw : vec2(0.0);
  return vec4(s * clip.w, clip.zw);
}
// scene render ndc -> view ray (forward component 1, so ray * linear depth = the point)
vec3 sceneRay(vec2 ndc) {
  vec2 t = ndc * vec2(u.camRight.w, u.camUp.w);
  if (sceneWarped()) {
    vec2 q = ndc * u.lens3.zw;
    float a = length(q);
    t = a > 1e-7 ? q / a * tan(min(a, 1.565)) : vec2(0.0);
  }
  return u.camFwd.xyz + u.camRight.xyz * t.x - u.camUp.xyz * t.y;
}
// a scene pixel's angle at the centre of the view (radians)
float scenePixelAngle() { return 2.0 * (sceneWarped() ? u.lens3.w : atan(u.camUp.w)) / u.fogP.z; }

vec2 motionVector(vec4 curClip, vec4 prevClip) {
  if (curClip.w <= 1e-5 || prevClip.w <= 1e-5) return vec2(0.0);
  return (warpNdc(curClip.xy / curClip.w) - warpNdc(prevClip.xy / prevClip.w)) * 0.5;
}

uint pcg(uint v) {
  uint s = v * 747796405u + 2891336453u;
  uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u;
  return (w >> 22u) ^ w;
}
float h01(uint v) { return float(pcg(v)) * (1.0 / 4294967296.0); }

float hash2(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  float a = hash2(i), b = hash2(i + vec2(1, 0)), c = hash2(i + vec2(0, 1)), d = hash2(i + vec2(1, 1));
  return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
float fbm(vec2 p) { return vnoise(p) * 0.55 + vnoise(p * 2.07 + 13.1) * 0.3 + vnoise(p * 4.13 + 7.7) * 0.15; }

// ---- Stage 4: volumetrics & atmosphere -------------------------------------------------------------------------
// For now: an analytic sky gradient with a sun glow, and exponential distance fog toward it.
// Later: physically based sky (Rayleigh/Mie), aerial perspective, height fog, froxel volumetric light/shadows.
const vec3 ZENITH = vec3(0.16, 0.34, 0.78);
const vec3 HORIZON = vec3(0.62, 0.74, 0.86);
const vec3 BELOW = vec3(0.30, 0.34, 0.30);

// Sky-view LUT coordinates: x = azimuth from the sun 0..180 deg, y = elevation packed around the horizon
// (sign(e) sqrt(|e| / 90 deg)), where the sky changes fastest.
vec2 skyViewUV(vec3 d) {
  float el = asin(clamp(d.y, -1.0, 1.0));
  float t = sign(el) * sqrt(abs(el) / 1.5707963);
  vec2 a = d.xz, s = u.sunDir.xz;
  float la = length(a), ls = length(s);
  float c = (la > 1e-5 && ls > 1e-5) ? dot(a, s) / (la * ls) : 1.0;
  return vec2(acos(clamp(c, -1.0, 1.0)) / 3.14159265, 0.5 + 0.5 * t);
}
// The night sky's own faint light (airglow + starlight + zodiacal light): ~1e-3 of a clear day's sky, bluish,
// brighter toward the horizon (longer path through the glowing layer). sky_night scales it.
vec3 nightGlow(float y) { return u.sky5.w * 2e-4 * vec3(0.32, 0.42, 1.0) * (1.6 - 0.6 * clamp(y, 0.0, 1.0)); }
vec3 skyAmbient(float ny) { return texture(skyAmbLUT, vec2(mix(0.25, 0.75, ny * 0.5 + 0.5), 0.5)).rgb * u.sky0.y + nightGlow(1.0) * (ny * 0.35 + 0.65); }
float skyRain() { return u.cld1.w > 0.5 ? 0.0 : u.env0.x; }   // with volumetric clouds, the clouds are the overcast
vec3 overcast(vec3 c) {   // rain: the cloud deck is grey (clouds aren't simulated yet)
  return mix(c, vec3(dot(c, vec3(0.2126, 0.7152, 0.0722)) * 0.85), skyRain() * 0.85);
}
vec3 skyColor(vec3 d) {
  if (u.sky0.x > 0.5) {   // the physical atmosphere (sky_common.glsl); below the horizon: the ground's light
    vec3 h = normalize(vec3(d.x, max(d.y, 0.0), d.z) + vec3(0.0, 1e-4, 0.0));
    vec3 c = texture(skyViewLUT, skyViewUV(h)).rgb * u.sky0.y + nightGlow(h.y);
    if (d.y < 0.0) c = mix(c, texture(skyAmbLUT, vec2(0.25, 0.5)).rgb * u.sky0.y + nightGlow(0.0) * 0.3, smoothstep(0.0, 0.08, -d.y));
    return overcast(c);
  }
  float y = d.y;
  vec3 c = y >= 0.0 ? mix(HORIZON, ZENITH, pow(clamp(y, 0.0, 1.0), 0.55)) : mix(HORIZON, BELOW, pow(clamp(-y, 0.0, 1.0), 0.45));
  float s = max(dot(d, u.sunDir.xyz), 0.0);
  c = overcast(c);
  c += u.sunCol.rgb * (pow(s, 12.0) * 0.18 + pow(s, 200.0) * 0.6) * (1.0 - 0.95 * skyRain());
  return c * (0.35 + 0.65 * clamp(u.sunDir.w / 3.0, 0.0, 2.0));
}

vec3 atmosphere(vec3 c, vec3 wp) {
  vec3 d = wp - u.camPos.xyz;
  float dist = length(d);
  float f = 1.0 - exp(-dist * u.fogP.x);
  vec3 dir = d / max(dist, 1e-4);
  dir.y = max(dir.y, 0.0);   // ground fog takes the horizon's colour, not the ground's
  return mix(c, skyColor(normalize(dir + vec3(0.0, 1e-4, 0.0))), f);
}
