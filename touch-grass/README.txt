touch grass
===========

The start of a small PvP FPS. Right now: a 100 x 100 m plane covered in lawn grass, pill-shaped players,
basic FPS movement, and a bot that stands there doing nothing.

Run touchgrass_prebuilt.exe (Windows, any Vulkan GPU). It starts borderless fullscreen.

Controls
--------
  Mouse          look
  W A S D        move
  Space          jump
  Shift          sprint
  Alt (hold)     walk (walk_speed, 1.5 m/s)
  Ctrl or C      crouch
  `              debug console: command line + every setting (frees the mouse)
  F keys         one menu per settings category (the same key closes it):
                   F1 GRASS  F2 WIND  F3 TRAMPLE  F4 LIGHT  F5 PIPELINE  F6 LENS  F7 SENSOR  F8 EXPOSURE
                   F9 FOCUS  F10 SHUTTER  F12 CAMERA
                   Shift+F1 SKY  Shift+F2 CLOUDS  Shift+F3 WEATHER  Shift+F4 LENS DIRT  Shift+F5 RIG
                   Shift+F6 PROCESS  Shift+F7 CODEC  Shift+F8 GRADE  Shift+F9 PLAYER  Shift+F10 VIDEO
                   Shift+F12 SHADOWS  Ctrl+F1 SHADING  Ctrl+F2 VOLUMETRIC
                 The binds are always shown along the bottom of the screen (show_binds 0 hides them).
                   Ctrl+F3 LOOK (the recording format)
  1-9 0 - =      camera presets (press the same key again for its next variant):
                   1 Skate: VX1000 + death lens        2 Police POV: chest-mounted body cam
                   3 Surveillance: CCTV on a pole       4 Vintage digital: CCD digicam / early VGA
                   5 Old video: VHS / Hi8 / MiniDV      6 Landscape: ultra-wide / telephoto
                   7 Cinematic: anamorphic / spherical  8 Vintage film: 35mm / 16mm / Super 8
                   9 Experimental: tiny planet / Lensbaby / Petzval
                   0 Nightlife: direct flash point-and-shoot (sets night; leaving puts the time back)
                   - Documentary: handheld / ENG camera = Retro gaming: Game Boy Camera / pixel camera
  Backspace      back to the default camera   (console: "presets" lists them, "presets N" applies one)
  [ ]            rig presets: locked, handheld, shoulder rig, helmet cam, gimbal, tripod, steadicam,
                   run and gun, braced, nervous, drunk, exhausted (on top of the camera preset)
  Esc            free the mouse (click to grab it again)
  F11 / Alt+Enter  fullscreen / window
  Ctrl+Q         quit

Debug console
-------------
Left: a command line. Right: a slider for every setting.
  - drag a slider, mouse wheel over it to nudge, right click to reset it to default
  - the white tick on each slider marks the default, changed settings show in yellow
  - commands: help, pipeline, graph, lens, sensor, camera, af, image, sky, weather, wipe, chill, presets [n], cvars [filter], reset [name|all], save, clear, bot, quit
  - <name> prints a setting, <name> <value> sets it. Tab completes, up/down is history.
Settings are saved to touchgrass.cfg next to the exe when the console closes.

The settings: grass length, length variance, blade width, density, LOD distance and minimum density,
far-blade widening, lean, mowing (cuts the texture's tip off), which blade texture, colour variation,
lawn patches, brightness, saturation, root darkening, translucency, specular, normal and roughness strength;
wind strength, direction, speed, wavelength, gusts, gust size, flutter; how far and hard pills push the
grass aside; sun direction, height and strength, sky light, fog, exposure; FOV, sensitivity, speed, jump,
gravity, vsync.

Video settings and anti-aliasing (Shift+F10 VIDEO, src/video.h)
----------------------------------------------------------------
  quality        0 low, 1 medium, 2 high (default), 3 ultra: sets grass density + LOD distance, shadow map size
                 and taps, contact shadows, reflections, GI, cloud and fog march resolution/steps, MSAA and AA
                 together. Changing any of those by hand turns it to 4 (custom). Rough GPU cost at 720p on a
                 3090 Ti: low 1.6 ms, medium 3.0, high 4.8, ultra 10.
  display_mode   0 window, 1 borderless fullscreen (same as F11 / Alt+Enter, and saved)
  vsync, fps_max frame cap (0 = none); the cap waits before input is read, so it adds no lag
  low_latency, render_scale
  msaa           scene multisampling 0 = 2x, 1 = 4x, 2 = 8x (falls back to what the GPU has). Switches live:
                 the 4 scene pipelines are rebuilt and the render graph makes the new targets.
  aa             anti-aliasing on top of MSAA, run on the finished scene (stage 5) before the camera chain, so
                 grain, codec blocks and the OSD stay crisp:
                   0 none
                   1 FXAA (fxaa.frag): finds edges by local luma contrast, walks along them, blends across.
                     One frame, ~0.03 ms. Doesn't fix sub-pixel shimmer.
                   2 TAA (taa.frag, default): the scene is rendered a sub-pixel step off each frame (Halton 2,3
                     over 8 frames; only gl_Position moves, motion vectors stay unjittered) and blended into a
                     history: reprojected by the velocity of the nearest surface in 3x3, Catmull-Rom resampled,
                     variance-clipped to the new frame's colours in YCoCg (no ghosting), blended in tone-mapped
                     space (no firefly smears), more of the new frame when things move fast. ~0.04 ms.
  taa_blend      share of each new frame (lower = steadier, higher = sharper in motion)
  taa_sharpen    contrast-adaptive sharpen after TAA (on a copy, so the history never compounds it)

Input latency: the mouse is raw input (no acceleration), applied the moment it arrives. Mouse and keys are read
after the frame has waited for the GPU and for a swapchain image, right before the camera is built, so nothing
blocks between reading them and drawing them. One frame in flight (low_latency 1). With vsync: a 2-image FIFO
swapchain, so no finished frame queues behind another. Without: immediate present (tears, newest frame out at
once). The camera rig drags behind the mouse by default (rig_drag 1, RIG menu: the camera body's mass on its
spring mount, with the mount's overshoot; the crosshair shows where you really aim). rig_drag 0 puts the view
exactly where you aim, with only the bob / shake / kicks on top.

The render pipeline
-------------------
Every frame runs these 12 stages in this order. Most of the later ones are placeholders for now, ready to be
filled in one at a time. Type "pipeline" in the console, or set show_pipeline 1, to see each stage with its
GPU time.
   1  Geometry & Material          metallic/roughness Surface, SSS, emissive; the glass pill     lighting.glsl, glass.frag
   2  Physically Based Lighting    sun: GGX + Smith + multiscatter, shadow map (PCSS), contact   lighting.glsl, shadows.h
   3  GI & Reflections             sky IBL, screen-space reflections, screen-space GI           lighting.glsl, gi.frag
   4  Volumetrics & Atmosphere     physical sky, volumetric clouds + shadows, aerial perspective, sky_*, cloud*, ibl_*,
                                   ray-marched shadowed fog, height fog, haze, sky IBL            vol_light, volumetrics.frag
   5  HDR Scene Buffer             RGBA16F radiance, RG16F velocity, D32 depth -> R32F linear depth
   6  Camera Lens Simulation       projection/fisheye, distortion, CA, vignetting, softness      lens.frag
   7  Optical Aberrations          DoF; then shutter, lens dirt + bloom + halation (pre-sensor)  optics.frag, lens_dirt.frag
   8  Sensor Simulation            photosites: shot/read/FPN/hot pixels, ISO, Bayer + demosaic   sensor.frag
   9  Exposure & White Balance     auto exposure (shutter/aperture/ISO) + auto white balance     exposure.frag
  10  Digital Image Processing     GT7 tone map + rolloff, sharpening (bloom settings live here)  dip.frag
  11  Video Compression Simulation Y'CbCr, chroma subsampling, 8x8 DCT, I/P frames, rate control codec_*.frag
  12  Color Grading & Output       lift/gamma/gain, split toning, vibrance, dither, then the UI   grade.frag
Stages 1-4 share one scene pass (4x MSAA) and write into the stage 5 buffers:
  - HDR framebuffer: RGBA16F linear radiance, no tone mapping. Everything up to stage 11 stays floating point.
  - velocity buffer: RG16F screen motion per pixel (UV units, now minus last frame). Covers the camera, the
    pills and the grass swaying in the wind (motion_wind 0 leaves the wind out).
  - depth buffer: D32 reverse-Z. A resolve pass turns it into R32F linear depth in metres, keeping the
    nearest sample per pixel.
Stages 6-11 are post effects: each is one fullscreen shader, listed in POST_FX in main.cpp with the stage 5
buffers it reads (shaders/post_common.glsl has the helpers: depthAt, velocityAt, worldPosAt, sceneHDR).
Each can be switched off (stage_lens, stage_optics, stage_sensor, stage_exposure, stage_dip, stage_codec).
Stage 12 always runs.

The render graph (src/rgraph.h) wires it all up. Every frame the passes declare what they write and read;
the graph then
  - drops passes nobody needs (a switched-off stage isn't in the frame at all; the depth resolve only runs
    when something reads depth),
  - gives every texture an image from a pool and reuses images once a texture is finished with,
  - builds and caches the render passes and framebuffers, picks load/store ops (an MSAA buffer that is only
    resolved is never written to memory), and puts the barriers between passes,
  - times every pass on the GPU.
Console: "graph" lists the passes (and which got culled), the textures and the pooled images with GPU ms.
show_buffer shows a stage 5 buffer on screen: 1 depth, 2 velocity (hue = direction, velocity_view_scale
amplifies it), 3 the raw HDR scene, 4 HDR overexposure (red above 1.0, magenta above 16).

Shading, shadows, GI (stages 1-4)
--------------------------------
src/shadows.h + shaders/lighting.glsl, gi.frag, scene_hist.frag, vol_light.frag, glass.frag. Every setting is in
the SHADOWS (Shift+F12), SHADING (Ctrl+F1) and VOLUMETRIC (Ctrl+F2) menus; each part switches off on its own.
  - Materials: the metallic/roughness workflow (base colour, metalness, roughness), occlusion, emission,
    thin translucency (blades) and subsurface scattering (thick things). By the spawn stand three test pills
    (props): glass, polished gold (metal) and jade (subsurface). The players' plastic has its own roughness /
    metalness / SSS, and their visors glow (pill_emissive).
  - GGX microfacet BRDF: Trowbridge-Reitz distribution (widened for the sun's disc), height-correlated Smith
    visibility, Schlick Fresnel, and multiple-scattering energy compensation (brdf_multiscatter) so rough
    metals don't lose light. The diffuse gets what the specular leaves.
  - Image-based lighting: the sky + clouds captured every frame, prefiltered GGX levels + irradiance, split-sum,
    with specular occlusion and multi-bounce AO (Jimenez).
  - Sun shadow map: one shadow_res^2 orthographic map around you (shadow_range), its centre snapped to whole
    texels so edges don't crawl. Pills, props and grass blades cast. Filtering: hard, PCF, or PCSS (default) where
    the blocker distance and the sun's real angular size set the penumbra (shadow_softness exaggerates it).
  - Contact shadows: a short screen-space ray toward the sun through last frame's depth, for occluders too small
    for the map.
  - Screen-space reflections: a ray through last frame's scene (reprojected, refined by bisection) on glossy
    surfaces (ssr_max_rough), fading to the IBL off screen and on rougher surfaces.
  - Screen-space GI, multi-bounce: rays from every pixel through the scene's depth gather the light of what they
    hit (and take away the sky they hide). That light already holds last frame's GI, so a bounce is added every
    frame. Accumulated over frames at gi_res, read back by the scene next frame. Emissive surfaces light their
    surroundings through it.
  - Subsurface scattering: an energy-conserving wrap per colour channel from the mean free path (sss_radius),
    plus light transmitted through the body toward the sun (Beer-Lambert over the real thickness of the capsule).
  - Glass: ray traced against its exact capsule per pixel: exact Fresnel, refraction in and out (Snell, total
    internal reflection), absorption over the path inside, reflections (SSR / IBL + the sun's glint), a coloured
    analytic shadow. Drawn over the resolved scene and refracting a copy of it.
  - Volumetric fog and light (vol_march): the nearest vol_dist metres of air are ray marched: height fog made
    uneven by drifting 3D noise (fog_noise), lit by the sun through the shadow map and the clouds (real shafts
    from pills and cloud gaps) and by the sky. Beyond it the height fog and haze stay analytic.
  - light_debug shows each part: 1 albedo, 2 normals, 3 roughness, 4 metalness, 5 AO, 6 sun visibility,
    7 contact shadows, 8 shadow map texels, 9 GI (green bounce, red occlusion), 10 reflections, 11 direct only,
    12 indirect only, 13 emission + transmission. Each pass is timed in "graph" / show_pipeline.
  - More sky settings (SKY menu): planet radius, atmosphere thickness, Rayleigh / Mie scale heights, aerosol
    absorption, ozone layer height and width, night sky glow, sun limb darkening, stars and their twinkle.

Stage 6: the lens
-----------------
src/lens.h (model, profiles) + shaders/lens_common.glsl, lens.frag. The scene is rendered as a normal pinhole
image; the lens pass then works out, for every screen pixel, which ray the lens would bring there and looks
that ray up. So fisheye and distortion are real ray mappings:
  screen pixel -> radius on the sensor -> undo radial distortion (k1, k2) -> lens projection gives the ray's
  angle -> read the scene render along that ray.
The renderer automatically renders the scene wide enough for the lens (up to lens_max_angle; past that you
see the dark edge of the image circle).
  - projections: rectilinear, equidistant / equisolid fisheye, stereographic, orthographic
  - focal length in mm on a sensor width in mm (lens_focal 0 keeps your fov setting at the screen edge)
  - radial distortion k1 (+ barrel, - pincushion), k2 (moustache)
  - lateral chromatic aberration: each tap is one wavelength at its own magnification, weighted so white
    stays white (no hard red/blue copies)
  - vignetting: natural falloff computed for the projection (cos^4 for rectilinear), plus optical (cat's eye)
    vignetting that fades out as you stop down from the widest aperture (lens_fstop vs lens_wide_open)
  - edge softness: a small fixed blur disk that grows toward the corners
Profiles (lens_profile): 0 ideal, 1 35mm prime (default, subtle), 2 16mm wide zoom, 3 action cam,
4 10mm fisheye, 5 cheap webcam. Picking one copies its values into the lens_* settings; changing any of
those afterwards switches to 6 custom. Type "lens" in the console for the profiles and what the current
settings work out to (equivalent focal length, FOV, render FOV and resolution, GPU time).
Debug: lens_debug 1 distortion grid (straight world lines, red image circle edge), 2 vignetting map with
10% contours, 3 CA map (red-blue split in pixels), 4 split screen (left half without the lens). The
readout in the corner shows the numbers and the lens pass's GPU time.
Performance:
  - one pass at screen resolution
  - CA and softness share their taps (lens_quality: 3 / 7 / 12), and a pixel that needs neither takes one
    tap, so the "ideal" profile is a single texture read
  - no noise and a fixed tap pattern, so it's stable from frame to frame
  - depth and velocity get warped the same way only when a later stage actually reads them (render graph)
  - fisheye lenses don't render the scene rectilinear (a 170 degree rectilinear image puts its pixels in the
    corners and stretches the middle ~10x: jagged). The scene is rendered straight in angle space
    (equidistant): grass, pills and the sky are projected per vertex / per pixel, the ground is found along
    each pixel's ray, and every pass that turns a scene pixel back into a ray (fog, clouds, shafts, motion
    vectors) uses the same mapping. So the fisheye gets about one scene pixel per output pixel everywhere.
    render_scale still trades sharpness for speed.

The sky
-------
src/sky.h + shaders/sky_common.glsl, sky_transmittance/multiscatter/view/ambient.frag. Type "sky".
A procedural physical atmosphere after Hillaire 2020 ("A Scalable and Production Ready Sky and Atmosphere
Rendering Technique"): a planet (6360 km) with 100 km of air, Earth's measured coefficients:
  - Rayleigh scattering by air molecules (~1/wavelength^4: blue sky, red sunsets), 8 km scale height
  - Mie scattering by aerosols (grey, forward: the glow round the sun, the pale horizon), 1.2 km scale
    height, Cornette-Shanks phase with sky_mie_g; humidity and rain add aerosols
  - ozone absorption around 25 km (why twilight stays blue)
  - multiple scattering (Hillaire's isotropic approximation, second order / (1 - transfer)), and light
    bounced off the ground (sky_ground_albedo)
Tables, all small and on the GPU: transmittance 256x64 and multiple scattering 32x32 (rebuilt only when
the atmosphere's settings change), sky view 192x108 and sky light 2x1 (every frame, they follow the sun).
The whole scene uses them: the sky and the sun's disc (real radiance through the atmosphere, limb darkened,
capped by sky_sun_clamp for HDR headroom), the sun's colour on everything (worked out on the CPU from the
same model: it reddens at sunset and goes out when the planet shadows it), sky light on surfaces, sky
reflections, the fog's colour and the weather haze. sun_pitch now goes to -10 for twilight.
sky_model 0 brings back the old gradient sky. sky_debug 1 shows the tables. sky_altitude lifts the camera.

Sun, clouds, fog and sky lighting
---------------------------------
src/clouds.h + shaders/clouds_common.glsl, cloud_shadow, clouds, cloud_resolve, ibl_capture, ibl_filter,
volumetrics.frag. "sky" shows the time, coverage, the sun through the clouds and the GPU times.
  - the sun: sky_time puts it where it is at that hour (solar declination + hour angle from sky_latitude and
    sky_day); sky_time_speed runs the clock. Its light is what the atmosphere lets through, times the cloud
    shadow at each point. It's a disc (sun_size): smooth surfaces get a sphere-light highlight, not a
    pinpoint.
  - volumetric clouds: a cloud layer (cloud_bottom..cloud_top) following the planet's curve, shaped by a
    tiling 3D Perlin-Worley / Worley noise made at startup, cut by coverage (which varies region to region),
    eroded by detail. Lit by the sun at the cloud's height through the atmosphere (pink after sunset on the
    ground), self-shadowed, dual-lobe phase (silver linings), multiple scattering octaves, sky light from
    above and ground bounce from below. Ray marched at cloud_res with a jittered start each frame and
    accumulated over frames with reprojection + neighbourhood clamping: stable, and it converges. Far clouds
    fade into the haze.
  - cloud shadows: a 256x256 map of sunlight through the layer around you (snapped to its texels so it
    doesn't crawl): on the ground and everything else, on the air's glow, on the ground in the sky capture.
    Sunbeams come through the gaps (the light shafts see the clouds).
  - dynamic weather (weather_dynamic, on by default): coverage drifts on its own around cloud_coverage;
    heavy cover rains (it sets env_rain and env_humidity, which feed the lens drops, haze and aerosols).
    weather_dynamic 0 to set the rain by hand. The cloud field drifts with the wind (cloud_wind).
  - aerial perspective + fog: the stage 4 composite adds the air between you and every surface: the
    atmosphere's own Rayleigh/Mie scattering (the same coefficients as the sky), exponential ground fog
    (fog per metre at the ground, fog_height, fog_phase_g) integrated exactly along the ray, and the
    weather haze. All lit by the sun through the clouds and by the sky.
  - IBL: every frame the sky + clouds are captured into a 128x64 equirect map, prefiltered for GGX roughness
    in 4 levels and convolved to irradiance. Surfaces get their sky light from the irradiance (so a face
    toward a bright part of the sky is brighter) and reflections from the prefiltered levels with a split-sum
    BRDF. sky_ibl 0 goes back to the simple sky light.
  - debug: sky_debug 1 (all the tables, the cloud shadow map, the IBL capture + irradiance), cloud_debug 1
    clouds only, 2 cloud shadows on the ground.

Weather, the lens surface, volumetrics, the camera rig
------------------------------------------------------
src/env.h + shaders/lens_sim.frag, lens_dirt.frag, vol_shafts.frag, volumetrics.frag; src/camrig.h.
Type "weather" for the state (dew point, lens temperature, visibility, rig offsets, GPU times).
Weather: env_rain, env_humidity, env_air_temp, env_dust, env_haze and the wind. Rain is overcast (less sun),
wetter and hazier.
The front element's surface is simulated on the GPU every frame (a persistent map at lens_sim_res):
  - rain drops land at the rate rain passes through the lens relative to the camera: look up or run into
    the rain and you collect more, look down and you collect none. Small drops stick, heavy ones run
    "down", which is world gravity projected on the lens (tilt the camera and they run sideways), and they
    leave a film. Drops refract the image and are seen out of focus. They dry by temperature, humidity and sun.
  - condensation: the lens has its own temperature, following the air (lens_thermal_tau). Below the dew
    point it fogs, edges first, and clears again as it warms. "chill" = a camera 15 C colder than the air.
  - dust specks settle over time (more with wind), glow when backlit, and rain washes them off
  - smudges: a fixed pattern of grease and a fingerprint, lens_smudge
  Everything on the glass scatters light into a wide halo (veiling glare, energy conserving), so it shows
  most against the sun and the sky. Stopping down (lens_fstop) makes dirt sharper, as on a real lens.
  "wipe" cleans it. lens_dirt_debug 1 shows the surface (blue water, cyan film, yellow dust, white fog).
Volumetric scattering (stage 4): single scattering in the air between the camera and the scene.
Extinction comes from haze (which swells with humidity), rain and dust. Sun in-scattering uses a
Henyey-Greenstein phase function (the glow around the sun in haze), sky in-scattering is isotropic, and
transmittance applies to what's behind. Light shafts: a screen-space march toward the sun over the sky mask
(at half res), so things in front of the sun shadow the haze. vol_strength, vol_shafts, vol_sky_dist.
Camera rig: the camera is a mass on springs (one per rotation and position axis, rig_*_freq / rig_*_damp)
pulling it toward the head. It's pushed by footstep impulses (rate and strength from walking speed),
landings, the body's acceleration, hand tremor and breathing (smooth sums of sines, not per-frame noise)
and wind buffeting. The human part:
  - rig_shake + rig_tremor_freq   physiological tremor (~10 Hz; slower and bigger when tired)
  - rig_breath + rig_breath_rate  a breathing cycle (quick inhale, long exhale) lifting and tilting the chest
  - rig_exertion                  running and sprinting wind you: faster, deeper breaths and more tremor,
                                  recovering over ~10 s
  - rig_sway                      postural sway, the slow 0.1-0.5 Hz wander of a body balancing
  - rig_bob                       the gait itself, from locomotion data: walking vaults over the stance leg
                                  (highest mid-stance, dropping into each heel strike, ~5 cm, ~2 steps/s);
                                  running is a bouncing spring (lowest mid-stance, a flight phase, ~6-7 cm,
                                  ~3 steps/s, less bounce at a sprint); walk/run blend by speed, crouching
                                  always walks; it fades in over the first steps and out over the last
  - rig_gaze                      the eyes hold their target: the head counter-tilts against the bob
  - rig_stride_var                every step a bit different in timing and strength (more when winded)
  - rig_lean                      leaning forward to accelerate and while running, back when stopping
  - rig_run_heave                 running: the breathing's rise and tilt, big and locked to the feet (one breath
                                  per 4 steps, quick inhale, longer exhale), growing as you get winded
  - rig_run_sway                  running: the camera swings left/right onto each planted foot, snapping across
                                  at the footfall and hanging over the foot through the stance
  - rig_step_accent               every footfall lands as a hard hit (peaks 20 ms after the strike, gone in
                                  ~100 ms, applied after the springs so it isn't rounded off): down, a nod, a
                                  roll and a kick toward the foot. Run and gun has all three turned way up.
  - rig_gait_sway                 walking shifts the body over each planted foot (and rolls toward it)
  - rig_bank                      the camera rolls into fast turns
  - rig_correct                   the operator re-aims every second or two: small flicks with the rig's overshoot
Rig presets (rig_mode, or [ and ] in game): locked, handheld, shoulder rig, helmet cam, gimbal, tripod,
steadicam, run and gun, braced, nervous, drunk, exhausted. Editing any rig setting makes it "custom". The aim stays the
head's; the crosshair is drawn where the head points. The rig's motion is real camera motion, so it shows
in the velocity buffer: motion blur and rolling shutter react to it.

Pipeline review (processing order and why)
------------------------------------------
scene -> volumetrics (air between camera and scene) -> lens (projection/distortion/CA) -> depth of field ->
shutter (motion blur + rolling shutter) -> lens glare (front element dirt, bloom, halation) -> meter/AF ->
sensor (noise, clipping, Bayer) -> exposure/WB -> tone curve -> sharpen -> codec -> grade -> UI.
  - the shutter integrates the image the lens forms, so it runs before anything fixed to the camera:
    drops and dust on the glass don't smear or skew when the camera moves (they used to)
  - bloom, halation and lens glare are light being scattered, so they happen before the sensor clips it:
    the sun's glare now saturates and gets sensor noise like real glare, and the meter sees it. They share
    one blur pyramid (the lens dirt had its own 4-pass chain before)
  - the lens surface sim moves drops in whole texels (accumulated on the CPU) and all its rates are per
    second, so it looks the same at 30 and 240 fps (bilinear advection used to blur more at high fps)
  - rain turns the sky grey and hides the sun's glow (the sky used to stay blue while it poured)
  - the codec's rate control sees the camera rig's motion, not just the mouse
  - lens dirt reads 5 map taps per pixel instead of 25

Stages 10-12: image processing, compression, grade
--------------------------------------------------
src/process.h + shaders/bloom_*.frag, tonemap.glsl, dip.frag, sharpen.frag, codec_*.frag, grade.frag.
Type "image" for the current settings, the codec profiles and GPU times.
Stage 10 (scene light in, display out), in the order a camera does it:
  - bloom: a mip chain (Call of Duty AW 13-tap down, Karis-weighted first level so specks can't flicker,
    tent up), mixed in by energy (it moves light, doesn't add it). bloom_strength, bloom_levels.
  - halation: highlights above halation_threshold get a small red/orange halo, like light that went
    through the sensor stack and bounced back. halation_strength.
  - tone curve with highlight rolloff, tm_curve:
      0 GT7. Port of Polyphony Digital's gt7_tone_mapping.cpp (SIGGRAPH 2025 course supplemental, MIT
        licence, credited in tonemap.glsl): per-channel toe/linear/shoulder curve blended with an ICtCp
        version that keeps hue and fades chroma near the peak. SDR mode, 250 cd/m2 target (tm_target_nits),
        scene 1.0 = tm_scene_nits. The tm_gt7_* settings are its curve parameters.
      1 ACES fit, 2 video camera knee (tm_knee), 3 hard clip. tm_highlight_desat fades highlights to white
        for 1 and 2.
  - sharpening: unsharp mask on gamma-encoded luma, with coring (sharpen_coring, so noise isn't sharpened)
    and a halo limit (sharpen_halo).
Stage 11, a real block codec running as encoder + decoder each frame:
  - Y'CbCr at codec_bits (banding), chroma subsampling codec_chroma 4:4:4 / 4:2:2 / 4:2:0 / 4:1:1
  - 8x8 DCT, quantised with the JPEG tables scaled by codec_quality (blocking, ringing, mosquito noise)
  - keyframes every codec_gop frames. In between, P frames encode only the difference from the last
    decoded frame, moved by one motion vector per 16x16 macroblock. What the quantiser drops stays wrong
    until the next keyframe: smearing, and blocks that drag with motion.
  - rate control: P frames get coarser the faster the camera moves (codec_motion_cost, codec_rate_speed),
    like a fixed bitrate running out on a fast pan. Keyframes get more bits.
  - decoder: bilinear chroma upsampling, deblocking filter (codec_deblock)
  - codec_profile: camera file (default, subtle), broadcast, streaming, phone video call, old webcam
Stage 12, the grade: warm/cool + tint, lift/gamma/gain, contrast around mid grey, split toning (hue +
amount for shadows and highlights), saturation, vibrance, then an 8x8 ordered dither into the 8-bit output.
Debug: dip_debug 1 bloom, 2 halation, 3 tone curve plot (scene stops vs output), 4 sharpening detail;
codec_debug 1 block grid + frame type/quantiser, 2 prediction error, 3 chroma only.
Cost: bloom ~13 small passes (shared with the lens dirt), codec 7 full-res passes of 8 taps each (~0.3-0.6 ms at 1080p on a mid GPU).

Camera presets and the LOOK stage (src/look.h, shaders/look.frag, streak*.frag)
-------------------------------------------------------------------------------
A preset resets every camera setting (lens, sensor, exposure, focus, shutter, camera, rig, process, codec,
grade, look) to default and then sets its own list, so presets never inherit each other's leftovers. Adding
one = a line in PRESETS (look.h).
The LOOK stage (Ctrl+F3, runs before the grade) is the recording medium:
  - look_aspect: crop to 4:3, 1.85, 2.39... with black bars; look_fps: the recorder's frame rate (frames held)
  - look_format 1 pixels (look_lines tall, look_palette 1 Game Boy, 2 greys, 3 N levels, Bayer dither)
  - 2 analog tape: luma / chroma bandwidth in TV lines (look_luma_tvl, look_chroma_tvl), chroma delay,
    SNR in dB, tracking errors + head-switch band, dropouts, interlacing (look_interlace, fields from velocity)
  - 3 digital video (scan lines + interlace, DV codec from the CODEC stage), 4 film: grain in stops
    (look_grain, look_grain_size), gate weave, exposure flicker, rounded gate corners
  - look_osd: 1 camcorder REC + date, 2 CCTV camera/clock, 3 body cam UTC, 4 date imprint, 5 tape PLAY counter
  - look_debug 1: split view (left: before)
  Test lines also take run 1 / sprint 1 / walkkey 1 / crouch 1 (hold W / W+Shift / W+Alt / C) and turn D (degrees a second); the log reports the
  rig's RMS and peak motion per shot, plus the gait (speed, steps/s, bob up/down and side to side).
Optics added for the presets: lens_projection 5 little planet (stereographic, camera turned to the ground),
lens_anamorphic (squeezed oval bokeh) + lens_streak (blue horizontal streaks off highlights), lens_swirl
(Petzval cat's-eye swirl), lens_sweet + lens_sweet_blur (Lensbaby sweet spot), sensor_smear (CCD vertical
smear), flash + flash_gn (on-camera flash from its guide number, a real point light in the shading), and
rig_mount (1 chest, 2 low/hip, 3 security camera on a pole at rig_mount_height that pans to follow you).

Render tests (developer): put lines in obj\shots.txt ("name preset 5 yaw 30 cvar value ...") and build.bat
runs touchgrass.exe --shots, which renders each into obj\shots\name.png in a window that's never shown and
writes obj\shots\log.txt (fps, GPU ms per pass, console warnings). Empty the file to skip it.

The camera body: exposure, white balance, focus, shutter
---------------------------------------------------------
src/camera.h + shaders/camera_stats.frag, dof_coc/dof_blur/optics.frag, shutter.frag.
A GPU pass measures the image on the sensor every frame (32x18 meter grid + 8x8 cells over the AF zone:
brightness, colour, focus contrast, subject distance) into a 32x20 texture that is copied back to the CPU and
read 2 frames later. That delay is the camera's measurement latency. The control loops run on that:
  - auto exposure (ae_mode 1 program, 2 shutter priority, 0 manual): the meter (ae_meter matrix /
    centre-weighted / spot) wants the scene's average at ae_key. Exposure adapts in stops, with separate
    speeds for brightening and darkening (ae_speed_up / ae_speed_down) and a dead band (ae_tolerance) so it
    doesn't breathe. The program splits the exposure into shutter and ISO at the lens's f-number: shutter
    first, down to 1/ae_min_shutter, then ISO up to ae_max_iso, then slower still. "OUT OF LIGHT" /
    "TOO BRIGHT" when it runs out. The sensor gets the matching number of photons, so a dark scene is a
    noisy one. Reference: 1/4000 s at f/2, ISO 100 is the sunny default scene; lens_nd adds an ND filter.
  - auto white balance: grey world on near-neutral cells, constrained to the blackbody locus (a frame full
    of lawn can't turn magenta). Adapts in mireds (awb_speed, awb_tolerance); awb_strength < 1 keeps some
    of the light's warmth like real cameras.
  - autofocus (af_mode): 1 contrast detect steps the lens and climbs the contrast hill. With the 2-frame
    latency it overshoots and comes back, and on low-contrast subjects it sweeps end to end: real focus
    hunting. 2 phase detect knows the subject's distance and tracks it (needs detail in the AF zone).
    3 hybrid: phase to get close, contrast to finish. af_retrigger, af_sensitivity and af_tolerance keep it
    from refocusing on every small change; af_speed is the focus motor. "af" in the console restarts it.
  - depth of field (stage 7): thin-lens blur circle from focal length, f-number, sensor width and the
    focus distance. Computed at lens_dof_res as CoC + downsample, then a 48-tap scatter-as-gather blur
    (no background bleeding onto sharp foregrounds), then a full-res composite.
  - shutter (stage 8): the exposure time gives motion blur over exactly the time the shutter is open
    (velocity buffer, shutter_taps). sensor_readout is the rolling shutter: rows are read top to bottom
    over that many ms, so fast pans skew. 0 = global shutter. Each sensor profile has its own readout.
    In daylight the auto exposure picks very fast shutters (like a real camera), so for visible motion
    blur use ae_mode 2 with lens_nd ~6 at 1/60.
Type "camera" for what it's doing. camera_hud 1 shows a viewfinder line and the AF zone brackets.
Debug: camera_debug 1 meter grid + AF cells, 2 depth-of-field blur map, 3 rolling shutter timing.
Cost: stats ~0.01 ms (640 texels), DoF 3 small passes at half res, shutter one pass.

Stage 8: the sensor
-------------------
src/sensor.h (model, profiles) + shaders/sensor_common.glsl, sensor.frag, demosaic.frag, sensor_view.frag.
There is no noise texture or overlay. Each photosite works out how many electrons it collected, and every
noise term follows from that:
  - photons -> electrons through the colour filter's quantum efficiency (blue and red catch fewer photons,
    so they're noisier than green)
  - shot noise: sqrt(electrons), for the signal and for the dark current alike
  - read noise in two parts: upstream (before the ISO gain) and ADC (after it), so at high ISO the ADC part
    matters less, as on real sensors; plus temporal row noise
  - fixed pattern: PRNU (gain spread), DSNU (offset spread), column offsets. The same every frame.
  - dark current, doubling every 6.3 C and building up over the shutter time; hot pixels are the few
    photosites that leak much more (fixed positions, exponential spread of brightness)
  - full well / ADC clipping and ADC bit depth
  - colour noise: a Bayer RGGB filter, each photosite sees one colour, and Malvar-He-Cutler demosaicing
    spreads its noise into the neighbours' missing colours (sensor_cfa 0 records RGB per photosite instead)
ISO: exposure_ev sets how bright the picture is; sensor_iso sets how much of that is light and how much is
gain. Raising ISO at the same brightness means fewer photons, so more shot noise. A brighter exposure_ev
also means more photons, so a cleaner picture. Above base ISO the ADC clips before the well is full, so
dynamic range drops.
Profiles (sensor_profile): full frame (default), APS-C, phone, action cam, cheap webcam. Each sets the
full well, read noise, bit depth, fixed pattern, dark current, hot pixels and the sensor width (lens_sensor).
Type "sensor" for the profiles and what the settings work out to: electrons per unit, clip, dynamic range,
mid-grey SNR, dark electrons, hot pixel count, GPU time.
Debug: sensor_debug 1 raw Bayer mosaic, 2 noise only (amplified), 3 SNR map in dB, 4 fixed pattern only,
5 hot pixel map. sensor_freeze 1 stops the temporal noise so only the fixed pattern is left.
Performance:
  - one hash-driven pass, one Gaussian draw per photosite plus one per row
  - demosaic is 13 reads
  - sensor_res below 1 runs both at lower resolution (coarser grain, like a lower-res camera)

Render guidelines
-----------------
Every stage that gets filled in follows these:
  - independent, reusable modules (one shader + one POST_FX line per effect, graph-managed textures)
  - GPU shaders wherever it makes sense
  - no full-resolution work where lower resolution is enough (blur, bloom, DoF, luminance at half/quarter res)
  - temporally stable from frame to frame (reproject with the velocity buffer instead of flickering)
  - no generic static noise overlays; any noise has to come from a physical cause and move with it
  - no excessive cinematic effects; defaults stay subtle
  - physically motivated parameters (f-stop, focal length, shutter, ISO, Kelvin) where possible
  - every setting is a console cvar with a sensible default
  - extensible for future camera models
  - a debug view (show_buffer) for each intermediate render target
  - GPU profiling of every pass (pipeline / graph commands)
  - no unnecessary dependencies

How the grass works
-------------------
After GPU Gems ch. 7 ("Rendering Countless Blades of Waving Grass") and Pixelant's "Rendering millions of
grass blades" write-up.
  - Textures: tools_bake_grass.ps1 takes the three lighter, unburnt blades from goochie's scan
    (uploads\blendertc-grass-texture-7744695.png) and straightens each one along its centre line for the
    colour. The normal and roughness maps follow goochie's reference (uploads\image.png): smooth, no veins.
    The normal twists the blade about its axis, facing out at the tip (blue), 45 degrees halfway (magenta),
    ~63 degrees at the root (pink-red). Roughness is nearly matte (white), slightly glossier toward the
    edges and the tip. Output is in assets\: grass_albedo.png,
    grass_normal.png, grass_roughness.png and grass_maps_preview.png (all three side by side). The game
    gets the same maps at 32x256 per blade, in src\grass_tex.inc.
  - Every blade is a textured card built in the vertex shader. There is no mesh and no per-blade data.
    The field is cut into 4 m tiles. The CPU skips the tiles outside the view and draws each of the rest as
    one instanced draw. Blades in a tile follow the R2 low-discrepancy sequence, so any first N of them are
    spread evenly. Far tiles just draw fewer, each blade fades out by shrinking, and the ones left get wider
    so the lawn stays covered.
  - 4x MSAA with alpha-to-coverage (alpha is sharpened with fwidth, and the mipmaps keep the blade's
    coverage), so the edges stay crisp without sorting.
  - Wind: travelling sine waves, a scrolling gust noise and a fast per-blade flutter, all stronger toward
    the tip. The blade bends on a curve and keeps roughly its length. Pills push the grass aside and cast
    a soft contact shadow on it.
  - Shading: wrapped diffuse, sunlight through the blade from behind (less through the thick midrib),
    GGX specular from the roughness map, darker toward the roots, fog.

Building
--------
Run build.bat. It finds Visual Studio / Build Tools with vswhere (falls back to g++), recompiles the
shaders if the Vulkan SDK's glslc is installed (otherwise it uses the committed SPIR-V in src\spv), rebakes
the grass maps when the scan or the bake script has changed, builds touchgrass.exe and copies it to
touchgrass_prebuilt.exe. Raw C++17 and Vulkan (vulkan-1.dll is loaded at run time), Win32, no libraries.
The settings / debug font is goochie's Minecraftia (assets\minecraftia.ttf, from uploads\, baked into the exe):
drawn at its native 8px size (caps 7px, line 11px), one font pixel per screen pixel, never scaled up. The glyphs
are read from the TTF's own outlines and sampled on its pixel grid (no GDI hinting; GDI is only a fallback).
Panels, line spacing and the pipeline table size themselves from the font. build.bat checks it: it runs
"touchgrass.exe --fontdump" (no window), which writes obj\font_preview.png (4x) and obj\font_info.txt.
