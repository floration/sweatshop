// Cvars, the Minecraftia UI font, the per-category menus (F keys), and the debug console (`): a command line on the left and a slider for
// every cvar on the right. Everything is saved to touchgrass.cfg next to the exe.
#pragma once

// name, default, min, max, step, group, help
#define CVARS(X) \
  X(grass_length,       0.12f,  0.01f,  1.5f,   0.005f, "GRASS",   "blade length in metres") \
  X(grass_length_var,   0.08f,  0.f,    1.f,    0.01f,  "GRASS",   "length variance as a fraction of the length (0 = all the same)") \
  X(grass_width,        0.022f, 0.002f, 0.1f,   0.001f, "GRASS",   "blade card width in metres") \
  X(grass_density,      900.f,  0.f,    4000.f, 10.f,   "GRASS",   "blades per square metre up close") \
  X(grass_lod_dist,     9.f,    1.f,    100.f,  0.5f,   "GRASS",   "full density out to this many metres, then it thins out") \
  X(grass_lod_min,      0.04f,  0.005f, 1.f,    0.005f, "GRASS",   "thinnest density far away (fraction)") \
  X(grass_far_width,    3.f,    1.f,    8.f,    0.1f,   "GRASS",   "how much thinned-out blades widen to keep the lawn covered") \
  X(grass_lean,         0.25f,  0.f,    0.9f,   0.01f,  "GRASS",   "random lean of each blade") \
  X(grass_mow,          0.f,    0.f,    0.6f,   0.01f,  "GRASS",   "cut this much off the blade texture's tip (fresh mowed look)") \
  X(grass_blade,        -1.f,   -1.f,   2.f,    1.f,    "GRASS",   "blade texture: -1 mixes all three, 0/1/2 uses just one") \
  X(grass_tint_var,     0.15f,  0.f,    1.f,    0.01f,  "GRASS",   "per-blade colour variation") \
  X(grass_patch,        0.18f,  0.f,    1.f,    0.01f,  "GRASS",   "big soft colour patches across the lawn") \
  X(grass_bright,       1.f,    0.2f,   3.f,    0.01f,  "GRASS",   "albedo brightness") \
  X(grass_saturation,   1.f,    0.f,    2.f,    0.01f,  "GRASS",   "albedo saturation") \
  X(grass_ao,           0.65f,  0.f,    1.f,    0.01f,  "GRASS",   "darkening toward the roots") \
  X(grass_translucency, 0.6f,   0.f,    2.f,    0.01f,  "GRASS",   "sunlight coming through the blades from behind") \
  X(grass_spec,         0.5f,   0.f,    3.f,    0.01f,  "GRASS",   "specular strength") \
  X(grass_normal,       1.f,    0.f,    3.f,    0.01f,  "GRASS",   "normal map strength") \
  X(grass_roughness,    1.f,    0.2f,   2.f,    0.01f,  "GRASS",   "roughness map scale") \
  X(grass_show,         1.f,    0.f,    1.f,    1.f,    "GRASS",   "draw the grass at all") \
  X(wind_strength,      0.22f,  0.f,    1.5f,   0.01f,  "WIND",    "steady wind bend") \
  X(wind_dir,           30.f,   0.f,    360.f,  1.f,    "WIND",    "wind direction in degrees") \
  X(wind_speed,         2.5f,   0.f,    20.f,   0.1f,   "WIND",    "how fast the waves and gusts travel, m/s") \
  X(wind_wavelength,    5.f,    0.5f,   40.f,   0.1f,   "WIND",    "distance between wind waves, m") \
  X(wind_gust,          0.3f,   0.f,    1.5f,   0.01f,  "WIND",    "gust strength") \
  X(wind_gust_scale,    10.f,   1.f,    80.f,   0.5f,   "WIND",    "gust size, m") \
  X(wind_flutter,       0.06f,  0.f,    0.5f,   0.01f,  "WIND",    "fast per-blade flutter") \
  X(trample_radius,     0.35f,  0.f,    3.f,    0.01f,  "TRAMPLE", "extra radius around a pill that pushes grass aside, m") \
  X(trample_strength,   0.8f,   0.f,    2.f,    0.01f,  "TRAMPLE", "how hard pills push the grass flat") \
  X(sun_yaw,            35.f,   0.f,    360.f,  1.f,    "LIGHT",   "sun direction in degrees") \
  X(sun_pitch,          35.f,   -10.f,  90.f,   0.5f,  "LIGHT",   "sun height in degrees") \
  X(sun_intensity,      3.f,    0.f,    10.f,   0.05f,  "LIGHT",   "sun strength") \
  X(ambient,            0.55f,  0.f,    3.f,    0.01f,  "LIGHT",   "sky light") \
  X(sky_reflect,        1.f,    0.f,    3.f,    0.01f,  "LIGHT",   "stage 3: how much the sky shows in glossy reflections") \
  X(fog,                0.0015f,0.f,    0.1f,   0.0001f,"LIGHT",   "stage 4: ground fog extinction per metre at ground level (height fog with the physical sky)") \
  X(fog_height,         40.f,   2.f,    2000.f, 1.f,    "LIGHT",   "ground fog scale height, metres (density halves every 0.69x this)") \
  X(fog_phase_g,        0.6f,   0.f,    0.95f,  0.01f,  "LIGHT",   "ground fog forward scattering (glow toward the sun)") \
  X(sun_size,           1.f,    0.f,    10.f,   0.05f,  "LIGHT",   "the sun's angular size vs the real one (0.53 deg): disc and soft specular highlights") \
  X(stage_lens,         1.f,    0.f,    1.f,    1.f,    "PIPELINE","stage 6 camera lens simulation (projection, distortion, CA, vignetting, softness)") \
  X(stage_optics,       1.f,    0.f,    1.f,    1.f,    "PIPELINE","stage 7 optics: depth of field from the focus (lens_dof)") \
  X(stage_sensor,       1.f,    0.f,    1.f,    1.f,    "PIPELINE","stage 8 image sensor (photon/shot noise, read noise, fixed pattern, hot pixels, Bayer)") \
  X(stage_exposure,     1.f,    0.f,    1.f,    1.f,    "PIPELINE","stage 9 exposure and white balance") \
  X(stage_dip,          1.f,    0.f,    1.f,    1.f,    "PIPELINE","stage 10 digital image processing (the tone curve: off = raw clipped HDR)") \
  X(stage_codec,        1.f,    0.f,    1.f,    1.f,    "PIPELINE","stage 11 video compression: Y'CbCr, chroma subsampling, DCT blocks, I/P frames") \
  X(show_pipeline,      0.f,    0.f,    1.f,    1.f,    "PIPELINE","list the 12 stages with GPU times in the corner") \
  X(show_buffer,        0.f,    0.f,    4.f,    1.f,    "PIPELINE","look at a frame buffer: 0 final, 1 depth, 2 velocity, 3 raw HDR scene, 4 HDR overexposure") \
  X(motion_wind,        1.f,    0.f,    1.f,    1.f,    "PIPELINE","velocity buffer includes the grass moving in the wind (0 = camera/objects only)") \
  X(velocity_view_scale,20.f,   1.f,    200.f,  1.f,    "PIPELINE","show_buffer 2: how much to amplify motion vectors") \
  X(lens_profile,       1.f,    0.f,    6.f,    1.f,    "LENS",    "preset: 0 ideal, 1 35mm prime, 2 16mm wide zoom, 3 action cam, 4 10mm fisheye, 5 cheap webcam, 6 custom") \
  X(lens_projection,    0.f,    0.f,    5.f,    1.f,    "LENS",    "0 rectilinear, 1 equidistant fisheye, 2 equisolid fisheye, 3 stereographic, 4 orthographic, 5 little planet (looks straight down)") \
  X(lens_focal,         0.f,    0.f,    600.f,  0.5f,   "LENS",    "focal length in mm (0 = follow the fov setting)") \
  X(lens_sensor,        36.f,   4.f,    50.f,   0.1f,   "LENS",    "sensor width in mm (36 full frame, 23.6 APS-C, 6.2 phone/action cam)") \
  X(lens_k1,            0.01f,  -0.5f,  0.5f,   0.005f, "LENS",    "radial distortion r^2 term (+ barrel, - pincushion)") \
  X(lens_k2,            0.f,    -0.5f,  0.5f,   0.005f, "LENS",    "radial distortion r^4 term (moustache distortion with k1 of the other sign)") \
  X(lens_ca,            0.6f,   0.f,    20.f,   0.1f,   "LENS",    "lateral chromatic aberration: red/blue size difference at the edge, per mille") \
  X(lens_vignette,      0.35f,  0.f,    1.f,    0.01f,  "LENS",    "natural vignetting (cos^4 falloff for this projection), 1 = fully physical") \
  X(lens_vignette_optical,0.15f,0.f,    1.f,    0.01f,  "LENS",    "optical (cat's eye) vignetting wide open; fades out over 2 stops") \
  X(lens_fstop,         2.f,    1.f,    22.f,   0.1f,   "LENS",    "aperture f-number") \
  X(lens_wide_open,     1.8f,   1.f,    8.f,    0.1f,   "LENS",    "the lens's widest aperture") \
  X(lens_softness,      0.3f,   0.f,    6.f,    0.05f,  "LENS",    "edge softness: blur radius in pixels in the corners (at 1080p)") \
  X(lens_quality,       1.f,    0.f,    2.f,    1.f,    "LENS",    "taps for CA + softness: 0 = 3, 1 = 7, 2 = 12 (the centre always takes 1)") \
  X(lens_max_angle,     80.f,   30.f,   85.f,   1.f,    "LENS",    "widest ray angle the scene is rendered for; past it is the dark image circle edge") \
  X(lens_debug,         0.f,    0.f,    4.f,    1.f,    "LENS",    "0 off, 1 distortion grid, 2 vignetting map, 3 CA map, 4 split (left: no lens)") \
  X(lens_anamorphic,    1.f,    1.f,    2.f,    0.01f,  "LENS",    "anamorphic squeeze (1 spherical, 1.33, 1.5, 2): oval bokeh, taller by the squeeze") \
  X(lens_streak,        0.f,    0.f,    3.f,    0.01f,  "LENS",    "horizontal flare streaks from bright light (an anamorphic's cylinder elements), blue") \
  X(lens_swirl,         0.f,    0.f,    1.f,    0.01f,  "LENS",    "Petzval swirl: out-of-focus discs squashed toward the edges along the radius, so the bokeh circles round") \
  X(lens_sweet,         0.f,    0.f,    0.8f,   0.01f,  "LENS",    "Lensbaby sweet spot: radius of the sharp area (fraction of the frame height, 0 = off)") \
  X(lens_sweet_blur,    16.f,   0.f,    40.f,   0.5f,   "LENS",    "blur outside the sweet spot, px at 1080p in the corners") \
  X(sensor_profile,     0.f,    0.f,    5.f,    1.f,    "SENSOR",  "preset: 0 full frame, 1 APS-C, 2 phone, 3 action cam, 4 cheap webcam, 5 custom") \
  X(sensor_iso,         100.f,  25.f,   51200.f,25.f,   "SENSOR",  "ISO in manual exposure (ae_mode 0); the auto modes pick their own") \
  X(sensor_base_iso,    100.f,  25.f,   800.f,  25.f,   "SENSOR",  "the sensor's native ISO (unity: full well = ADC full scale)") \
  X(sensor_fwc,         50000.f,1000.f, 100000.f,500.f, "SENSOR",  "full well capacity in electrons (bigger photosites hold more)") \
  X(sensor_headroom,    2.f,    0.f,    8.f,    0.1f,   "SENSOR",  "stops above scene value 1.0 where the sensor saturates at base ISO and 0 EV") \
  X(sensor_read_noise,  1.5f,   0.f,    20.f,   0.05f,  "SENSOR",  "upstream read noise, e- (before the ISO gain)") \
  X(sensor_adc_noise,   8.f,    0.f,    50.f,   0.1f,   "SENSOR",  "downstream / ADC noise at base ISO, e- (after the gain, so it fades at high ISO)") \
  X(sensor_row_noise,   0.3f,   0.f,    10.f,   0.05f,  "SENSOR",  "temporal row noise, e- (horizontal banding)") \
  X(sensor_bits,        14.f,   8.f,    16.f,   1.f,    "SENSOR",  "ADC bit depth") \
  X(sensor_prnu,        0.5f,   0.f,    5.f,    0.05f,  "SENSOR",  "fixed pattern: photo response non-uniformity, % gain spread") \
  X(sensor_dsnu,        0.5f,   0.f,    20.f,   0.05f,  "SENSOR",  "fixed pattern: dark signal non-uniformity, e- offset spread") \
  X(sensor_column_fpn,  0.2f,   0.f,    10.f,   0.05f,  "SENSOR",  "fixed pattern: column offsets, e- (vertical banding)") \
  X(sensor_dark_current,0.5f,   0.f,    100.f,  0.1f,   "SENSOR",  "dark current at 25 C, e-/s (doubles every 6.3 C)") \
  X(sensor_hot_ppm,     20.f,   0.f,    2000.f, 1.f,    "SENSOR",  "hot pixels per million photosites") \
  X(sensor_hot_rate,    2000.f, 0.f,    50000.f,100.f,  "SENSOR",  "typical hot pixel dark current at 25 C, e-/s") \
  X(sensor_temp,        35.f,   -20.f,  80.f,   1.f,    "SENSOR",  "sensor temperature, C") \
  X(sensor_shutter,     60.f,   1.f,    8000.f, 1.f,    "SENSOR",  "shutter time 1/N s in manual and shutter priority (motion blur, dark current build up over it)") \
  X(sensor_cfa,         1.f,    0.f,    1.f,    1.f,    "SENSOR",  "1 Bayer RGGB filter + demosaic (real colour noise), 0 full RGB per photosite") \
  X(sensor_smear,       0.f,    0.f,    2.f,    0.01f,  "SENSOR",  "CCD vertical smear: charge from bright light leaks into its whole column during readout (0 = CMOS)") \
  X(sensor_res,         1.f,    0.25f,  1.f,    0.05f,  "SENSOR",  "photosites vs screen pixels (lower = faster, coarser grain like a low-res camera)") \
  X(sensor_freeze,      0.f,    0.f,    1.f,    1.f,    "SENSOR",  "1 stops the temporal noise (what's left is the fixed pattern)") \
  X(sensor_debug,       0.f,    0.f,    5.f,    1.f,    "SENSOR",  "0 off, 1 raw Bayer mosaic, 2 noise only, 3 SNR map, 4 fixed pattern only, 5 hot pixel map") \
  X(sensor_debug_gain,  8.f,    1.f,    100.f,  1.f,    "SENSOR",  "amplification for sensor_debug 2 and 4") \
  X(ae_mode,            1.f,    0.f,    2.f,    1.f,    "EXPOSURE","0 manual (sensor_shutter, sensor_iso, lens_fstop), 1 program auto, 2 shutter priority (auto ISO)") \
  X(ae_meter,           0.f,    0.f,    2.f,    1.f,    "EXPOSURE","metering: 0 matrix (centre-biased, highlights held back), 1 centre-weighted, 2 spot (the AF zone)") \
  X(ae_key,             0.18f,  0.05f,  0.5f,   0.01f,  "EXPOSURE","the grey the meter aims the scene's average at") \
  X(ae_speed_up,        0.8f,   0.02f,  10.f,   0.01f,  "EXPOSURE","seconds to adapt when it has to brighten (stepping into shade)") \
  X(ae_speed_down,      0.35f,  0.02f,  10.f,   0.01f,  "EXPOSURE","seconds to adapt when it has to darken (looking at the sky)") \
  X(ae_tolerance,       0.2f,   0.f,    1.f,    0.01f,  "EXPOSURE","stops the meter may drift before exposure moves (keeps it steady)") \
  X(ae_min_shutter,     120.f,  2.f,    1000.f, 1.f,    "EXPOSURE","slowest shutter the program uses, 1/N s, before it raises ISO") \
  X(ae_max_iso,         6400.f, 100.f,  51200.f,100.f,  "EXPOSURE","highest ISO the auto modes go to") \
  X(lens_nd,            0.f,    0.f,    10.f,   1.f,    "EXPOSURE","ND filter in stops: lets a slow shutter (motion blur) through in daylight, 1/60 needs ~6") \
  X(awb_mode,          1.f,    0.f,    1.f,    1.f,    "EXPOSURE","white balance: 0 manual (wb_temp, wb_tint), 1 auto") \
  X(awb_speed,          1.5f,   0.05f,  20.f,   0.05f,  "EXPOSURE","seconds for auto white balance to adapt") \
  X(awb_strength,       0.85f,  0.f,    1.f,    0.01f,  "EXPOSURE","how fully auto WB neutralises the light (1 = fully, cameras keep some warmth)") \
  X(awb_tolerance,      6.f,    0.f,    50.f,   0.5f,   "EXPOSURE","mireds the estimate may drift before WB moves") \
  X(af_mode,            2.f,    0.f,    3.f,    1.f,    "FOCUS",   "0 manual (lens_focus), 1 contrast detect (hunts), 2 phase detect, 3 hybrid (phase then contrast)") \
  X(af_area,            0.12f,  0.03f,  0.6f,   0.01f,  "FOCUS",   "size of the AF zone in the centre, fraction of the frame width") \
  X(af_speed,           5.f,    0.2f,   40.f,   0.1f,   "FOCUS",   "focus motor speed, dioptres per second") \
  X(af_step,            0.35f,  0.02f,  2.f,    0.01f,  "FOCUS",   "contrast AF: first search step, dioptres") \
  X(af_sensitivity,     0.2f,   0.02f,  0.9f,   0.01f,  "FOCUS",   "contrast drop (fraction) that restarts focusing") \
  X(af_retrigger,       0.25f,  0.f,    3.f,    0.01f,  "FOCUS",   "seconds a change must last before AF reacts") \
  X(af_tolerance,       0.04f,  0.f,    0.5f,   0.005f, "FOCUS",   "phase AF dead band, dioptres") \
  X(lens_focus,         10.f,   0.2f,   1000.f, 0.1f,   "FOCUS",   "manual focus distance in metres") \
  X(lens_min_focus,     0.25f,  0.05f,  2.f,    0.01f,  "FOCUS",   "closest focus distance in metres") \
  X(lens_dof,           1.f,    0.f,    1.f,    1.f,    "FOCUS",   "depth of field from focal length, aperture and focus distance") \
  X(lens_dof_max,       24.f,   2.f,    64.f,   1.f,    "FOCUS",   "largest blur radius in pixels (at 1080p)") \
  X(lens_dof_res,       0.5f,   0.25f,  1.f,    0.05f,  "FOCUS",   "resolution of the blur passes vs the scene") \
  X(shutter_blur,       1.f,    0.f,    1.f,    0.01f,  "SHUTTER", "motion blur from the shutter time (1 = what that shutter really records)") \
  X(shutter_taps,       8.f,    2.f,    24.f,   1.f,    "SHUTTER", "samples along the motion during the exposure") \
  X(sensor_readout,     8.f,    0.f,    60.f,   0.5f,   "SHUTTER", "rolling shutter: ms to read the sensor top to bottom (0 = global shutter)") \
  X(camera_debug,       0.f,    0.f,    3.f,    1.f,    "SHUTTER", "0 off, 1 meter + AF zones, 2 depth of field (circle of confusion), 3 shutter timing") \
  X(camera_hud,         1.f,    0.f,    1.f,    1.f,    "SHUTTER", "viewfinder line: shutter, aperture, ISO, exposure, WB, focus") \
  X(exposure_ev,     0.f,    -6.f,   6.f,    0.05f,  "CAMERA",  "stage 9: exposure compensation in stops (manual mode: added to shutter/aperture/ISO)") \
  X(wb_temp,            6500.f, 2000.f, 12000.f,50.f,   "CAMERA",  "stage 9: white balance in K, set like a camera (lower = bluer picture)") \
  X(wb_tint,            0.f,    -1.f,   1.f,    0.01f,  "CAMERA",  "stage 9: white balance tint (+ magenta, - green)") \
  X(flash,              0.f,    0.f,    1.f,    1.f,    "CAMERA",  "on-camera flash: a point light just above the lens, fired every frame (inverse square falloff)") \
  X(flash_gn,           12.f,   2.f,    60.f,   0.5f,   "CAMERA",  "flash guide number, m at ISO 100 (right exposure at GN / f-number metres)") \
  X(sky_model,          1.f,    0.f,    1.f,    1.f,    "SKY",     "0 the old gradient sky, 1 physical atmosphere (Rayleigh + Mie + ozone, multiple scattering)") \
  X(sky_rayleigh,       1.f,    0.f,    5.f,    0.01f,  "SKY",     "air density (Rayleigh: the blue, and the red sunsets); 1 = Earth") \
  X(sky_mie,            1.f,    0.f,    20.f,   0.05f,  "SKY",     "aerosols / turbidity (Mie: the white glow round the sun and at the horizon); 1 = clear day") \
  X(sky_mie_g,          0.8f,   0.f,    0.95f,  0.01f,  "SKY",     "Mie phase anisotropy (higher = tighter glow around the sun)") \
  X(sky_ozone,          1.f,    0.f,    5.f,    0.01f,  "SKY",     "ozone layer absorption (keeps twilight blue)") \
  X(sky_ground_albedo,  0.3f,   0.f,    1.f,    0.01f,  "SKY",     "how much light the planet's surface bounces back into the sky") \
  X(sky_altitude,       0.f,    0.f,    30.f,   0.1f,   "SKY",     "the camera's height above sea level, km") \
  X(sky_multiscatter,   1.f,    0.f,    2.f,    0.01f,  "SKY",     "multiple scattering (1 = physical; 0 = single scattering only, darker skies)") \
  X(sky_ambient,        1.f,    0.f,    4.f,    0.01f,  "SKY",     "sky light on the scene (1 = what the sky actually sends)") \
  X(sky_sun_disc,       1.f,    0.f,    1.f,    1.f,    "SKY",     "draw the sun's disc") \
  X(sky_sun_clamp,      5000.f, 50.f,   60000.f,50.f,   "SKY",     "cap on the sun disc's radiance (the real one is ~15000x the sun's illuminance: HDR headroom)") \
  X(sky_debug,          0.f,    0.f,    1.f,    1.f,    "SKY",     "show the sky's tables: transmittance, sky view, sky light, cloud shadows, IBL capture + irradiance") \
  X(sky_ibl,            1.f,    0.f,    1.f,    1.f,    "SKY",     "image based lighting from the sky + clouds (diffuse irradiance, prefiltered GGX reflections)") \
  X(sky_time,           -1.f,   -1.f,   24.f,   0.05f,  "SKY",     "time of day in hours (moves the sun from latitude and day); -1 = set sun_pitch/sun_yaw by hand") \
  X(sky_time_speed,     0.f,    0.f,    600.f,  1.f,    "SKY",     "game hours per real minute (0 = the clock stands still)") \
  X(sky_latitude,       45.f,   -90.f,  90.f,   0.5f,   "SKY",     "latitude, degrees") \
  X(sky_day,            172.f,  1.f,    365.f,  1.f,    "SKY",     "day of the year (172 = midsummer)") \
  X(sky_planet_radius,  6360.f, 100.f,  20000.f,10.f,   "SKY",     "planet radius, km (smaller: the horizon dips, twilight lasts longer)") \
  X(sky_thickness,      100.f,  20.f,   400.f,  1.f,    "SKY",     "atmosphere thickness, km") \
  X(sky_rayleigh_height,8.f,    1.f,    30.f,   0.1f,   "SKY",     "air scale height, km (its density falls by e every this much)") \
  X(sky_mie_height,     1.2f,   0.1f,   10.f,   0.05f,  "SKY",     "aerosol scale height, km (higher: the haze reaches further up)") \
  X(sky_mie_absorb,     0.1f,   0.f,    0.9f,   0.01f,  "SKY",     "share of the aerosols' extinction that's absorbed (soot, smog) rather than scattered") \
  X(sky_ozone_height,   25.f,   5.f,    60.f,   0.5f,   "SKY",     "ozone layer centre, km") \
  X(sky_ozone_width,    15.f,   2.f,    40.f,   0.5f,   "SKY",     "ozone layer half thickness, km") \
  X(sky_night,          1.f,    0.f,    20.f,   0.1f,   "SKY",     "night sky glow (airglow + starlight); 1 = a moonless night in the country") \
  X(sky_limb,           1.f,    0.f,    1.6f,   0.01f,  "SKY",     "limb darkening of the sun's disc (1 = the real sun, 0 = a flat disc)") \
  X(sky_stars,          1.f,    0.f,    10.f,   0.05f,  "SKY",     "star brightness (they only show once the sky is dark)") \
  X(sky_star_twinkle,   0.5f,   0.f,    2.f,    0.01f,  "SKY",     "star twinkle (scintillation), stronger toward the horizon") \
  X(clouds,             1.f,    0.f,    1.f,    1.f,    "CLOUDS",  "volumetric clouds") \
  X(cloud_coverage,     0.45f,  0.f,    1.f,    0.01f,  "CLOUDS",  "how much of the sky is cloud (the weather moves it around this)") \
  X(cloud_density,      0.03f,  0.001f, 0.3f,   0.001f, "CLOUDS",  "extinction per metre in a cloud's densest part (0.03 = ~130 m visibility inside)") \
  X(cloud_bottom,       1500.f, 100.f,  8000.f, 50.f,   "CLOUDS",  "cloud base, metres above the ground") \
  X(cloud_top,          4000.f, 200.f,  12000.f,50.f,   "CLOUDS",  "cloud tops, metres above the ground") \
  X(cloud_detail,       1.f,    0.f,    2.f,    0.01f,  "CLOUDS",  "edge erosion by the detail noise") \
  X(cloud_wind,         10.f,   0.f,    80.f,   0.5f,   "CLOUDS",  "wind at cloud height, m/s (plus the ground wind's strength, along wind_dir)") \
  X(cloud_shadows,      1.f,    0.f,    1.f,    0.01f,  "CLOUDS",  "cloud shadows on the ground, the air and the sky light") \
  X(cloud_shadow_extent,8000.f, 1000.f, 40000.f,100.f,  "CLOUDS",  "metres covered by the cloud shadow map around the camera") \
  X(cloud_res,          0.25f,  0.125f, 1.f,    0.125f, "CLOUDS",  "resolution of the cloud ray march vs the scene (it's accumulated over frames)") \
  X(cloud_steps,        48.f,   8.f,    192.f,  1.f,    "CLOUDS",  "ray march steps through the cloud layer") \
  X(cloud_light_steps,  6.f,    1.f,    16.f,   1.f,    "CLOUDS",  "steps toward the sun from each sample (self shadowing)") \
  X(cloud_max_dist,     60.f,   5.f,    300.f,  1.f,    "CLOUDS",  "how far out clouds are drawn, km") \
  X(cloud_history,      0.9f,   0.f,    0.98f,  0.01f,  "CLOUDS",  "temporal accumulation (0 = this frame only, noisy)") \
  X(cloud_debug,        0.f,    0.f,    2.f,    1.f,    "CLOUDS",  "1 clouds only (transmittance as alpha over black), 2 cloud shadow on the ground only") \
  X(weather_dynamic,    1.f,    0.f,    1.f,    1.f,    "CLOUDS",  "weather changes by itself: coverage drifts, heavy cover rains (drives env_rain, env_humidity)") \
  X(weather_speed,      1.f,    0.f,    50.f,   0.1f,   "CLOUDS",  "how fast the weather changes (1: a front every ~10 minutes)") \
  X(env_rain,          0.f,    0.f,    1.f,    0.01f,  "WEATHER", "rain: 0 dry .. 1 downpour (overcast, drops on the lens, haze)") \
  X(env_humidity,       0.55f,  0.05f,  1.f,    0.01f,  "WEATHER", "relative humidity (haze, drying, dew point)") \
  X(env_air_temp,       18.f,   -20.f,  45.f,   0.5f,   "WEATHER", "air temperature in C") \
  X(env_dust,           0.15f,  0.f,    1.f,    0.01f,  "WEATHER", "airborne dust (settles on the lens, more with wind)") \
  X(env_haze,           0.05f,  0.f,    2.f,    0.01f,  "WEATHER", "aerosol extinction per km in clean dry air (0.05 = ~80 km visibility)") \
  X(vol_strength,       1.f,    0.f,    4.f,    0.01f,  "WEATHER", "volumetric scattering: in-scattered sun and sky light (1 = physical)") \
  X(vol_shafts,         1.f,    0.f,    1.f,    0.01f,  "WEATHER", "light shafts: occlusion of the sun along the view (screen-space)") \
  X(vol_sky_dist,       3000.f, 200.f,  20000.f,100.f,  "WEATHER", "metres of air counted in front of the sky") \
  X(lens_smudge,        0.15f,  0.f,    1.f,    0.01f,  "LENS DIRT","grease / fingerprints on the front element (veiling glare)") \
  X(lens_refraction,    1.f,    0.f,    4.f,    0.01f,  "LENS DIRT","how strongly water drops bend the image") \
  X(lens_drop_flow,     1.f,    0.f,    4.f,    0.01f,  "LENS DIRT","how fast heavy drops run down the glass") \
  X(lens_thermal_tau,   45.f,   2.f,    600.f,  1.f,    "LENS DIRT","seconds for the lens to reach air temperature (condensation clears)") \
  X(lens_sim_res,       0.25f,  0.125f, 0.5f,   0.0625f,"LENS DIRT","resolution of the lens surface simulation vs the screen") \
  X(lens_dirt_debug,    0.f,    0.f,    1.f,    1.f,    "LENS DIRT","show the lens surface: blue water, cyan film, yellow dust, white fog") \
  X(rig_mode,           1.f,    0.f,    12.f,   1.f,   "RIG",     "rig preset: 0 locked, 1 handheld, 2 shoulder rig, 3 helmet cam, 4 gimbal, 5 tripod, 6 steadicam, 7 run and gun, 8 braced/sniper, 9 nervous, 10 drunk, 11 exhausted, 12 custom ([ and ] cycle)") \
  X(rig_drag,           1.f,    0.f,    1.f,    1.f,    "RIG",     "1 the camera's mass drags behind the mouse (spring lag + overshoot), 0 the view follows the mouse exactly") \
  X(rig_mount,          0.f,    0.f,    3.f,    1.f,    "RIG",     "where the camera is: 0 at the eyes, 1 chest (body cam), 2 low at the hip (skate filmer), 3 a fixed security camera on a pole that follows you") \
  X(rig_mount_height,   4.5f,   1.f,    15.f,   0.1f,   "RIG",     "rig_mount 3: the security camera's height, m") \
  X(rig_rot_freq,      9.f,    1.f,    40.f,   0.1f,   "RIG",     "rotation spring natural frequency, Hz (low = heavy, laggy camera)") \
  X(rig_rot_damp,       0.55f,  0.05f,  2.f,    0.01f,  "RIG",     "rotation damping ratio (1 = critical, below overshoots)") \
  X(rig_pos_freq,       6.f,    1.f,    40.f,   0.1f,   "RIG",     "position spring natural frequency, Hz") \
  X(rig_pos_damp,       0.45f,  0.05f,  2.f,    0.01f,  "RIG",     "position damping ratio") \
  X(rig_shake,          0.12f,  0.f,    2.f,    0.01f,  "RIG",     "hand tremor (physiological, ~10 Hz) + slow hand drift, degrees") \
  X(rig_tremor_freq,    10.f,   4.f,    16.f,   0.1f,   "RIG",     "tremor frequency, Hz (8-12 normal; lower and bigger when tired or cold)") \
  X(rig_breath,         0.25f,  0.f,    3.f,    0.01f,  "RIG",     "breathing: the chest lifts and tilts the camera, degrees per breath") \
  X(rig_breath_rate,    14.f,   4.f,    40.f,   0.5f,   "RIG",     "breaths per minute at rest (rises with exertion)") \
  X(rig_exertion,       1.f,    0.f,    3.f,    0.01f,  "RIG",     "how much sprinting winds you: faster, deeper breathing and more tremor, recovering over ~10 s") \
  X(rig_sway,           0.15f,  0.f,    4.f,    0.01f,  "RIG",     "postural sway: the body's slow wander while standing (0.1-0.5 Hz), deg and cm") \
  X(rig_gait_sway,      0.5f,   0.f,    3.f,    0.01f,  "RIG",     "walking: the body shifts over each planted foot (side to side at half the step rate)") \
  X(rig_bob,            1.f,    0.f,    3.f,    0.01f,  "RIG",     "gait: the head's path while walking / running (vault over the leg walking, bounce and flight running)") \
  X(rig_gaze,           0.5f,   0.f,    1.f,    0.01f,  "RIG",     "gaze stabilisation: how much the head counter-tilts the bob to keep looking at the same spot (1 = fully)") \
  X(rig_stride_var,     0.06f,  0.f,    0.5f,   0.01f,  "RIG",     "step-to-step variation in timing and strength (people aren't metronomes)") \
  X(rig_lean,           1.f,    0.f,    3.f,    0.01f,  "RIG",     "leaning: forward when running and accelerating, back when stopping") \
  X(rig_run_heave,      0.3f,   0.f,    4.f,    0.05f,  "RIG",     "running: the chest heaving with the breath (locked to the stride, 1 breath per 4 steps), deg of tilt") \
  X(rig_run_sway,       0.3f,   0.f,    4.f,    0.05f,  "RIG",     "running: the camera swings left/right onto each planted foot, deg") \
  X(rig_step_accent,    0.3f,   0.f,    3.f,    0.05f,  "RIG",     "footstep accent: a hard short jolt down and toward the foot on every strike (strongest running)") \
  X(rig_bank,           0.3f,   0.f,    3.f,    0.01f,  "RIG",     "turning: the camera rolls into fast turns") \
  X(rig_correct,        0.15f,  0.f,    2.f,    0.01f,  "RIG",     "the operator's re-aiming: small quick corrections every second or two, degrees") \
  X(rig_step,           1.f,    0.f,    4.f,    0.01f,  "RIG",     "footstep impulses") \
  X(rig_land,           1.f,    0.f,    4.f,    0.01f,  "RIG",     "landing impact") \
  X(rig_wind,           0.5f,   0.f,    4.f,    0.01f,  "RIG",     "wind buffeting") \
  X(tm_curve,          0.f,    0.f,    3.f,    1.f,    "PROCESS", "stage 10 tone curve: 0 GT7 (Polyphony), 1 ACES fit, 2 video camera knee, 3 hard clip") \
  X(tm_scene_nits,      250.f,  25.f,   2000.f, 5.f,    "PROCESS", "what scene value 1.0 is in cd/m2 going into the curve (250 = SDR paper white)") \
  X(tm_target_nits,     250.f,  80.f,   1000.f, 5.f,    "PROCESS", "GT7: the display's peak / SDR paper white in cd/m2") \
  X(tm_gt7_alpha,       0.25f,  0.01f,  0.99f,  0.01f,  "PROCESS", "GT7 curve: shoulder (how hard highlights roll off)") \
  X(tm_gt7_gray,        0.538f, 0.1f,   1.f,    0.001f, "PROCESS", "GT7 curve: grey point where the toe ends") \
  X(tm_gt7_linear,      0.444f, 0.1f,   0.95f,  0.001f, "PROCESS", "GT7 curve: linear section, fraction of peak where the shoulder starts") \
  X(tm_gt7_toe,         1.28f,  1.f,    3.f,    0.01f,  "PROCESS", "GT7 curve: toe strength (shadow contrast)") \
  X(tm_knee,            0.8f,   0.4f,   0.98f,  0.01f,  "PROCESS", "video knee: encoded level where highlight rolloff starts") \
  X(tm_highlight_desat, 0.6f,   0.f,    1.f,    0.01f,  "PROCESS", "ACES/knee: highlights fade to white as they roll off (GT7 does its own)") \
  X(bloom_strength,     0.04f,  0.f,    0.5f,   0.005f, "PROCESS", "bloom: share of light scattered wide by lens and sensor (energy conserving)") \
  X(bloom_levels,       6.f,    2.f,    8.f,    1.f,    "PROCESS", "bloom: mip levels, each doubles the reach") \
  X(halation_strength,  0.1f,   0.f,    2.f,    0.01f,  "PROCESS", "halation: red glow around strong highlights (light bouncing off the sensor stack)") \
  X(halation_threshold, 2.f,    0.f,    20.f,   0.1f,   "PROCESS", "halation: scene brightness (after exposure) where it starts") \
  X(sharpen_amount,     0.5f,   0.f,    3.f,    0.01f,  "PROCESS", "in-camera sharpening (unsharp mask on luma)") \
  X(sharpen_radius,     1.f,    0.5f,   3.f,    0.05f,  "PROCESS", "sharpening radius in pixels") \
  X(sharpen_coring,     0.015f, 0.f,    0.1f,   0.001f, "PROCESS", "detail smaller than this isn't sharpened (keeps noise down)") \
  X(sharpen_halo,       0.3f,   0.f,    2.f,    0.01f,  "PROCESS", "how far edges may overshoot (0 = no halos)") \
  X(dip_debug,          0.f,    0.f,    4.f,    1.f,    "PROCESS", "0 off, 1 bloom only, 2 halation only, 3 tone curve plot, 4 sharpening detail") \
  X(codec_profile,      0.f,    0.f,    5.f,    1.f,    "CODEC",   "0 camera file, 1 broadcast, 2 streaming, 3 phone video call, 4 old webcam, 5 custom") \
  X(codec_quality,      90.f,   1.f,    100.f,  1.f,    "CODEC",   "quantiser quality, JPEG scale (lower = blockier)") \
  X(codec_chroma,       2.f,    0.f,    3.f,    1.f,    "CODEC",   "chroma subsampling: 0 4:4:4, 1 4:2:2, 2 4:2:0, 3 4:1:1") \
  X(codec_gop,          30.f,   1.f,    600.f,  1.f,    "CODEC",   "frames per keyframe (1 = every frame intra; long = smearing builds up)") \
  X(codec_motion_cost,  0.3f,   0.f,    5.f,    0.01f,  "CODEC",   "rate control: how much coarser P frames get per rad/s of motion") \
  X(codec_rate_speed,   0.5f,   0.02f,  5.f,    0.01f,  "CODEC",   "rate control reaction time in seconds") \
  X(codec_bits,         8.f,    6.f,    10.f,   1.f,    "CODEC",   "bits per Y'CbCr sample (banding)") \
  X(codec_deblock,      0.5f,   0.f,    1.f,    0.01f,  "CODEC",   "deblocking filter strength") \
  X(codec_debug,        0.f,    0.f,    3.f,    1.f,    "CODEC",   "0 off, 1 block grid + quantiser, 2 prediction error, 3 chroma only") \
  X(grade_contrast,     1.f,    0.5f,   2.f,    0.01f,  "GRADE",   "stage 12: contrast around mid grey") \
  X(grade_saturation,   1.f,    0.f,    2.f,    0.01f,  "GRADE",   "stage 12: saturation") \
  X(grade_vibrance,     0.f,    -1.f,   1.f,    0.01f,  "GRADE",   "stage 12: saturation that spares already saturated colours") \
  X(grade_lift,         0.f,    -0.2f,  0.2f,   0.002f, "GRADE",   "stage 12: lift (shadows)") \
  X(grade_gamma,        1.f,    0.5f,   2.f,    0.01f,  "GRADE",   "stage 12: gamma (midtones)") \
  X(grade_gain,         1.f,    0.5f,   2.f,    0.01f,  "GRADE",   "stage 12: gain (highlights)") \
  X(grade_temp,         0.f,    -1.f,   1.f,    0.01f,  "GRADE",   "stage 12: warm (+) / cool (-) grade") \
  X(grade_tint,         0.f,    -1.f,   1.f,    0.01f,  "GRADE",   "stage 12: magenta (+) / green (-) grade") \
  X(grade_shadow_hue,   210.f,  0.f,    360.f,  1.f,    "GRADE",   "stage 12: split toning, shadow hue in degrees") \
  X(grade_shadow_amt,   0.f,    0.f,    0.2f,   0.002f, "GRADE",   "stage 12: split toning, shadow amount") \
  X(grade_highlight_hue,40.f,   0.f,    360.f,  1.f,    "GRADE",   "stage 12: split toning, highlight hue in degrees") \
  X(grade_highlight_amt,0.f,    0.f,    0.2f,   0.002f, "GRADE",   "stage 12: split toning, highlight amount") \
  X(grade_dither,       1.f,    0.f,    1.f,    1.f,    "GRADE",   "stage 12: 8x8 ordered dither before the 8-bit output (no banding, fixed pattern)") \
  X(fov,                90.f,   50.f,   130.f,  1.f,    "PLAYER",  "horizontal field of view in degrees") \
  X(sens,               2.f,    0.1f,   20.f,   0.05f,  "PLAYER",  "mouse sensitivity (quake units)") \
  X(move_speed,         6.f,    1.f,    20.f,   0.1f,   "PLAYER",  "run speed in m/s (shift sprints)") \
  X(walk_speed,         1.5f,   0.5f,   4.f,    0.1f,   "PLAYER",  "walking speed in m/s (hold Alt)") \
  X(jump,               5.5f,   0.f,    20.f,   0.1f,   "PLAYER",  "jump speed") \
  X(gravity,            18.f,   1.f,    60.f,   0.5f,   "PLAYER",  "gravity") \
  X(quality,            2.f,    0.f,    4.f,    1.f,    "VIDEO",   "graphics quality: 0 low, 1 medium, 2 high, 3 ultra, 4 custom (sets grass, shadows, GI, reflections, clouds, fog, AA)") \
  X(display_mode,       1.f,    0.f,    1.f,    1.f,    "VIDEO",   "0 window, 1 borderless fullscreen (F11 / Alt+Enter toggle it)") \
  X(vsync,              0.f,    0.f,    1.f,    1.f,    "VIDEO",   "1 = vsync (2-image swapchain, nothing queued), 0 = uncapped, no wait for the display") \
  X(fps_max,            0.f,    0.f,    500.f,  1.f,    "VIDEO",   "frame rate cap (0 = none); waits before reading input, so it adds no lag") \
  X(low_latency,        1.f,    0.f,    1.f,    1.f,    "VIDEO",   "1 frame in flight + input read after the GPU/display waits (0 = 2 frames in flight, a bit more fps)") \
  X(render_scale,       1.f,    0.5f,   2.f,    0.05f,  "VIDEO",   "scene resolution vs the screen (raise for sharper, lower for speed)") \
  X(aa,                 2.f,    0.f,    2.f,    1.f,    "VIDEO",   "anti-aliasing after MSAA: 0 none, 1 FXAA (edges, cheap), 2 TAA (edges + shimmer: grass, specular; a little softer)") \
  X(msaa,               1.f,    0.f,    2.f,    1.f,    "VIDEO",   "multisampling for the scene (grass coverage): 0 = 2x, 1 = 4x, 2 = 8x") \
  X(taa_blend,          0.1f,   0.03f,  0.5f,   0.01f,  "VIDEO",   "TAA: how much of each new frame goes in (lower = smoother and steadier, higher = sharper in motion)") \
  X(taa_sharpen,        0.3f,   0.f,    1.f,    0.01f,  "VIDEO",   "TAA: sharpening after the resolve (gives back the detail the history softens)") \
  X(show_fps,           1.f,    0.f,    1.f,    1.f,    "VIDEO",   "fps and blade count in the corner") \
  X(show_binds,         1.f,    0.f,    1.f,    1.f,    "VIDEO",   "the menu key binds along the bottom of the screen") \
  X(shadows,            1.f,    0.f,    1.f,    1.f,    "SHADOWS", "sun shadow map (pills, props and grass cast; everything receives)") \
  X(shadow_res,         2048.f, 512.f,  4096.f, 512.f,  "SHADOWS", "shadow map resolution (texels per side)") \
  X(shadow_range,       30.f,   5.f,    120.f,  1.f,    "SHADOWS", "half size of the area around you the map covers, m (smaller = sharper)") \
  X(shadow_filter,      2.f,    0.f,    2.f,    1.f,    "SHADOWS", "0 hard, 1 PCF (fixed soft edge), 2 PCSS (penumbra from the sun's size and the occluder's distance)") \
  X(shadow_softness,    1.f,    0.f,    40.f,   0.1f,   "SHADOWS", "PCSS penumbra vs the real sun's 0.53 degrees") \
  X(shadow_taps,        16.f,   4.f,    16.f,   1.f,    "SHADOWS", "filter taps (each a hardware 2x2 compare)") \
  X(shadow_bias,        1.5f,   0.f,    6.f,    0.05f,  "SHADOWS", "normal offset in texels (against shadow acne; too much and shadows detach)") \
  X(shadow_grass,       1.f,    0.f,    1.f,    1.f,    "SHADOWS", "grass blades cast into the shadow map") \
  X(contact_shadows,    1.f,    0.f,    1.f,    1.f,    "SHADOWS", "screen-space contact shadows (small occluders the map misses)") \
  X(contact_length,     0.35f,  0.02f,  2.f,    0.01f,  "SHADOWS", "how far the contact shadow ray goes toward the sun, m") \
  X(contact_steps,      12.f,   4.f,    32.f,   1.f,    "SHADOWS", "contact shadow ray steps") \
  X(contact_grass,      0.5f,   0.f,    1.f,    0.01f,  "SHADOWS", "contact shadow strength on the grass (its blades already shade their roots)") \
  X(brdf_multiscatter,  1.f,    0.f,    1.f,    1.f,    "SHADING", "GGX multiple-scattering energy compensation (rough metals keep their brightness)") \
  X(spec_occlusion,     1.f,    0.f,    1.f,    1.f,    "SHADING", "specular occlusion from the AO (no sky reflection in crevices)") \
  X(ao_multibounce,     1.f,    0.f,    1.f,    1.f,    "SHADING", "multi-bounce AO: light bouncing inside occluded spots comes back, tinted by the albedo") \
  X(ssr,                1.f,    0.f,    1.f,    1.f,    "SHADING", "screen-space reflections (from last frame's scene), else the sky IBL") \
  X(ssr_max_rough,      0.4f,   0.f,    1.f,    0.01f,  "SHADING", "roughest surface that gets screen-space reflections") \
  X(ssr_steps,          24.f,   4.f,    64.f,   1.f,    "SHADING", "reflection ray steps (then 5 bisection steps)") \
  X(ssr_thickness,      0.35f,  0.02f,  2.f,    0.01f,  "SHADING", "how thick a surface in the depth buffer counts as, m") \
  X(ssr_dist,           25.f,   1.f,    100.f,  0.5f,   "SHADING", "longest reflection ray, m") \
  X(gi,                 1.f,    0.f,    1.f,    1.f,    "SHADING", "screen-space global illumination (multi-bounce over frames)") \
  X(gi_strength,        1.f,    0.f,    4.f,    0.01f,  "SHADING", "bounced light (1 = physical)") \
  X(gi_occlusion,       0.6f,   0.f,    1.f,    0.01f,  "SHADING", "sky light taken away where a GI ray hits something (1 = physical; grass already has AO)") \
  X(gi_rays,            4.f,    1.f,    16.f,   1.f,    "SHADING", "GI rays per pixel per frame") \
  X(gi_steps,           10.f,   2.f,    32.f,   1.f,    "SHADING", "GI ray steps") \
  X(gi_dist,            4.f,    0.2f,   20.f,   0.1f,   "SHADING", "GI ray length, m") \
  X(gi_thickness,       0.6f,   0.05f,  4.f,    0.01f,  "SHADING", "how thick a surface in the depth buffer counts as for GI, m") \
  X(gi_history,         0.9f,   0.f,    0.98f,  0.01f,  "SHADING", "GI temporal accumulation (0 = this frame only, noisy)") \
  X(gi_res,             0.5f,   0.25f,  1.f,    0.25f,  "SHADING", "resolution of the scene history (GI, reflections, contact shadows) vs the scene") \
  X(pill_roughness,     0.55f,  0.02f,  1.f,    0.01f,  "SHADING", "players' plastic: roughness") \
  X(pill_metalness,     0.f,    0.f,    1.f,    0.01f,  "SHADING", "players' plastic: metalness") \
  X(pill_sss,           0.35f,  0.f,    1.f,    0.01f,  "SHADING", "players' plastic: subsurface scattering") \
  X(pill_emissive,      3.f,    0.f,    50.f,   0.1f,   "SHADING", "the visor's glow (radiance; a sunlit white wall is ~1)") \
  X(sss_radius,         0.02f,  0.001f, 0.2f,   0.001f, "SHADING", "subsurface mean free path, m (how far light wanders inside)") \
  X(props,              1.f,    0.f,    1.f,    1.f,    "SHADING", "material test pills by the spawn: glass, gold (metal), jade (subsurface)") \
  X(glass_ior,          1.5f,   1.f,    2.5f,   0.01f,  "SHADING", "glass index of refraction (1.5 window glass, 1.33 water, 2.42 diamond)") \
  X(glass_roughness,    0.03f,  0.f,    0.6f,   0.01f,  "SHADING", "glass roughness (frosted)") \
  X(glass_absorption,   1.2f,   0.f,    20.f,   0.1f,   "SHADING", "glass absorption per metre (Beer-Lambert, green tint)") \
  X(light_debug,        0.f,    0.f,    13.f,   1.f,    "SHADING", "1 albedo 2 normal 3 rough 4 metal 5 AO 6 sun shadow 7 contact 8 shadow texels 9 GI 10 SSR 11 direct 12 indirect 13 emissive+SSS") \
  X(vol_march,          1.f,    0.f,    1.f,    1.f,    "VOLUMETRIC","ray-marched volumetric fog + light near you (shadow-mapped shafts, uneven fog)") \
  X(vol_steps,          32.f,   8.f,    128.f,  1.f,    "VOLUMETRIC","fog march steps") \
  X(vol_dist,           80.f,   5.f,    400.f,  1.f,    "VOLUMETRIC","how far the march goes, m (beyond it: analytic fog)") \
  X(vol_res,            0.5f,   0.25f,  1.f,    0.25f,  "VOLUMETRIC","resolution of the fog march vs the scene") \
  X(fog_noise,          0.5f,   0.f,    1.f,    0.01f,  "VOLUMETRIC","how uneven the ground fog is (0 = smooth height fog)") \
  X(fog_noise_size,     14.f,   1.f,    200.f,  0.5f,   "VOLUMETRIC","size of the fog's patches, m") \
  X(fog_drift,          0.6f,   0.f,    10.f,   0.05f,  "VOLUMETRIC","how fast the fog drifts with the wind, m/s") \
  X(look_format,        0.f,    0.f,    4.f,    1.f,    "LOOK",    "stage 12 recording medium: 0 off, 1 digital pixels (low res, palette), 2 analog tape, 3 digital tape (DV), 4 film") \
  X(look_lines,         0.f,    0.f,    2160.f, 1.f,    "LOOK",    "vertical resolution of the format, lines (0 = the screen's)") \
  X(look_aspect,        0.f,    0.f,    3.f,    0.001f, "LOOK",    "frame aspect ratio, black bars outside (0 = the screen's; 1.333 4:3, 1.85, 2.39)") \
  X(look_fps,           0.f,    0.f,    60.f,   1.f,    "LOOK",    "recording frame rate: frames are held between (0 = every rendered frame; 24 film, 18 Super 8)") \
  X(look_interlace,     0.f,    0.f,    1.f,    1.f,    "LOOK",    "interlaced video: odd lines are a field half a frame older (combing on motion)") \
  X(look_luma_tvl,      0.f,    0.f,    1200.f, 10.f,   "LOOK",    "horizontal luma resolution, TV lines per picture height (VHS 240, Hi8 400, DV 500, 0 = full)") \
  X(look_chroma_tvl,    0.f,    0.f,    600.f,  5.f,    "LOOK",    "horizontal colour resolution, TV lines (VHS ~30: the colour smears sideways)") \
  X(look_chroma_delay,  0.f,    0.f,    2.f,    0.01f,  "LOOK",    "colour lagging the picture to the right, % of the width (tape timing)") \
  X(look_snr,           0.f,    0.f,    60.f,   0.5f,   "LOOK",    "tape signal to noise ratio, dB (VHS ~42, Hi8 ~45; colour gets 4 dB worse; 0 = no tape noise)") \
  X(look_tracking,      0.f,    0.f,    4.f,    0.01f,  "LOOK",    "tape timebase wobble + head switching noise at the bottom of the frame") \
  X(look_dropouts,      0.f,    0.f,    20.f,   0.1f,   "LOOK",    "tape dropouts (oxide missing: white streaks) per second") \
  X(look_grain,         0.f,    0.f,    0.3f,   0.001f, "LOOK",    "film grain: density noise, stronger in the shadows (35mm ~0.02, 16mm ~0.04, Super 8 ~0.08)") \
  X(look_grain_size,    1.f,    0.2f,   4.f,    0.01f,  "LOOK",    "film grain size, px at 1080p (grows as the film format shrinks)") \
  X(look_weave,         0.f,    0.f,    8.f,    0.05f,  "LOOK",    "gate weave: the film frame shifting in the gate, px at 1080p") \
  X(look_flicker,       0.f,    0.f,    0.3f,   0.005f, "LOOK",    "exposure flicker between film frames, stops") \
  X(look_gate_round,    0.f,    0.f,    0.25f,  0.005f, "LOOK",    "rounded corners of the film gate (Super 8), fraction of the height") \
  X(look_mono,          0.f,    0.f,    1.f,    0.01f,  "LOOK",    "monochrome (1 = black and white)") \
  X(look_palette,       0.f,    0.f,    3.f,    1.f,    "LOOK",    "colour palette: 0 full, 1 Game Boy Camera (4 greens), 2 four greys, 3 look_levels per RGB channel") \
  X(look_levels,        6.f,    2.f,    32.f,   1.f,    "LOOK",    "look_palette 3: levels per channel") \
  X(look_dither,        1.f,    0.f,    1.f,    0.01f,  "LOOK",    "ordered (Bayer 4x4) dither before the palette, on the format's own pixels") \
  X(look_osd,           0.f,    0.f,    5.f,    1.f,    "LOOK",    "burned-in text: 0 none, 1 camcorder REC + date, 2 CCTV camera + timestamp, 3 body cam, 4 date imprint, 5 tape playback") \
  X(look_debug,         0.f,    0.f,    1.f,    1.f,    "LOOK",    "1 split: left half without the look")

enum CvarId {
#define CV_ENUM(n, d, lo, hi, st, g, h) CV_##n,
  CVARS(CV_ENUM)
#undef CV_ENUM
  CV_COUNT
};
struct CvarDef { const char* name; float def, lo, hi, step; const char* group; const char* help; };
static const CvarDef CVDEF[CV_COUNT] = {
#define CV_DEF(n, d, lo, hi, st, g, h) {#n, d, lo, hi, st, g, h},
  CVARS(CV_DEF)
#undef CV_DEF
};
static float cv[CV_COUNT];
#define CV(n) cv[CV_##n]
static bool cvDirty = false;            // unsaved changes
static void (*cvChanged)(int id) = 0;   // side effects (vsync rebuilds the swapchain)

static void cvSet(int id, float v) {
  const CvarDef& d = CVDEF[id];
  if (!(v == v)) return;
  if (v < d.lo) v = d.lo;
  if (v > d.hi) v = d.hi;
  if (d.step >= 1.f) v = floorf(v + 0.5f);
  if (cv[id] == v) return;
  cv[id] = v; cvDirty = true;
  if (cvChanged) cvChanged(id);
}
static int cvFind(const char* n) {
  for (int i = 0; i < CV_COUNT; i++) if (!_stricmp(CVDEF[i].name, n)) return i;
  return -1;
}
static void cvFormat(int id, char* b, size_t n) {
  const CvarDef& d = CVDEF[id];
  float v = cv[id];
  if (d.step >= 1.f) snprintf(b, n, "%d", (int)v);
  else if (d.step >= 0.1f) snprintf(b, n, "%.1f", v);
  else if (d.step >= 0.01f) snprintf(b, n, "%.2f", v);
  else snprintf(b, n, "%.4g", v);
}
static void cvSave() {
  FILE* f = fopen("touchgrass.cfg", "w");
  if (!f) return;
  fprintf(f, "// touch grass settings. Same commands as the console (`).\n");
  for (int i = 0; i < CV_COUNT; i++) { char b[32]; cvFormat(i, b, sizeof b); fprintf(f, "%s %s\n", CVDEF[i].name, b); }
  fclose(f);
  cvDirty = false;
}
static void cvLoad() {
  for (int i = 0; i < CV_COUNT; i++) cv[i] = CVDEF[i].def;
  FILE* f = fopen("touchgrass.cfg", "r");
  if (!f) return;
  char line[256];
  while (fgets(line, sizeof line, f)) {
    char k[64]; float v;
    if (sscanf(line, "%63s %f", k, &v) != 2) continue;
    int id = cvFind(k);
    if (id >= 0) { cv[id] = v; const CvarDef& d = CVDEF[id]; if (cv[id] < d.lo) cv[id] = d.lo; if (cv[id] > d.hi) cv[id] = d.hi; }
  }
  fclose(f);
  cvDirty = false;
}

// ---------------------------------------------------------------------------------------------------------------
// Font: Minecraftia at its native pixel size (one font pixel = one screen pixel, no scaling), into a 16x6 grid of
// 32x32 cells. Cell 95 (char 127) is solid white and is used for every box and slider.
// The glyphs are read straight from the TTF's outlines and sampled on the font's own pixel grid (fontFromOutlines),
// so every pixel is exactly as drawn: GDI hinting at small sizes thins pixel fonts. GDI is only the fallback.
static const u8 FONT_TTF[] = {
#include "font_minecraftia.inc"
};
static const int FONT_PX = 8;   // GDI fallback size (Minecraftia's base size)
static const int FA_W = 512, FA_H = 192, FA_CELL = 32;
struct FontInfo { int h, top, base; int adv[96]; };
static FontInfo FI;
static u8 fontAtlas[FA_W * FA_H];

struct TtfEdge { float x0, y0, x1, y1; };
struct TtfReader {
  const u8* d; size_t N;
  size_t head = 0, maxp = 0, hhea = 0, hmtx = 0, loca = 0, glyf = 0, cmap = 0, sub = 0;
  int longLoca = 0, ng = 0;
  u32 u16(size_t o) const { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }
  int s16(size_t o) const { return (int)(int16_t)u16(o); }
  u32 u32_(size_t o) const { return u16(o) << 16 | u16(o + 2); }
  int gidOf(u32 ch) const {
    u32 sc = u16(sub + 6) / 2; size_t ends = sub + 14, starts = ends + 2 * sc + 2, deltas = starts + 2 * sc, ros = deltas + 2 * sc;
    for (u32 s = 0; s < sc; s++) {
      if (ch > u16(ends + 2 * s)) continue;
      u32 st = u16(starts + 2 * s); if (ch < st) return 0;
      u32 ro = u16(ros + 2 * s); if (!ro) return (int)((ch + u16(deltas + 2 * s)) & 0xffff);
      u32 g = u16(ros + 2 * s + ro + 2 * (ch - st)); return g ? (int)((g + u16(deltas + 2 * s)) & 0xffff) : 0;
    }
    return 0;
  }
  size_t glyphAt(int g, size_t& len) const {
    if (g < 0 || g >= ng) { len = 0; return 0; }
    size_t a = longLoca ? u32_(loca + 4 * g) : u16(loca + 2 * g) * 2u, b = longLoca ? u32_(loca + 4 * g + 4) : u16(loca + 2 * g + 2) * 2u;
    len = b > a ? b - a : 0; return glyf + a;
  }
  // a glyph as straight edges (quadratics split in 4), composites resolved with their offsets
  void outline(int g, int dx, int dy, std::vector<TtfEdge>& E, int depth) const {
    size_t len; size_t o = glyphAt(g, len);
    if (!len || depth > 4) return;
    int nc = s16(o);
    if (nc < 0) {
      size_t p = o + 10; u32 fl;
      do {
        fl = u16(p); int cg = (int)u16(p + 2); p += 4; int ax, ay;
        if (fl & 1) { ax = s16(p); ay = s16(p + 2); p += 4; } else { ax = (int8_t)d[p]; ay = (int8_t)d[p + 1]; p += 2; }
        if (fl & 8) p += 2; else if (fl & 0x40) p += 4; else if (fl & 0x80) p += 8;
        outline(cg, dx + ((fl & 2) ? ax : 0), dy + ((fl & 2) ? ay : 0), E, depth + 1);
      } while (fl & 0x20);
      return;
    }
    std::vector<int> endPt(nc);
    for (int i = 0; i < nc; i++) endPt[i] = (int)u16(o + 10 + 2 * i);
    int np = nc ? endPt[nc - 1] + 1 : 0;
    size_t p = o + 10 + 2 * nc; p += 2 + u16(p);
    std::vector<u8> fl(np);
    for (int i = 0; i < np;) { u8 f = d[p++]; fl[i++] = f; if (f & 8) { int rep = d[p++]; while (rep-- && i < np) fl[i++] = f; } }
    std::vector<int> X(np), Y(np); int v = 0;
    for (int i = 0; i < np; i++) { if (fl[i] & 2) { int b = d[p++]; v += (fl[i] & 16) ? b : -b; } else if (!(fl[i] & 16)) { v += s16(p); p += 2; } X[i] = v + dx; }
    v = 0;
    for (int i = 0; i < np; i++) { if (fl[i] & 4) { int b = d[p++]; v += (fl[i] & 32) ? b : -b; } else if (!(fl[i] & 32)) { v += s16(p); p += 2; } Y[i] = v + dy; }
    int s = 0;
    for (int c = 0; c < nc; c++) {
      int e = endPt[c], n = e - s + 1;
      if (n < 2) { s = e + 1; continue; }
      std::vector<float> px, py; std::vector<bool> on;
      for (int k = 0; k < n; k++) {
        int i = s + k, j = s + (k + 1) % n;
        px.push_back((float)X[i]); py.push_back((float)Y[i]); on.push_back((fl[i] & 1) != 0);
        if (!(fl[i] & 1) && !(fl[j] & 1)) { px.push_back((X[i] + X[j]) * .5f); py.push_back((Y[i] + Y[j]) * .5f); on.push_back(true); }
      }
      int m = (int)px.size(), st0 = 0;
      while (st0 < m && !on[st0]) st0++;
      if (st0 == m) { s = e + 1; continue; }
      float cx = px[st0], cy = py[st0];
      for (int k = 1; k <= m; k++) {
        int i = (st0 + k) % m;
        if (on[i]) { E.push_back({cx, cy, px[i], py[i]}); cx = px[i]; cy = py[i]; continue; }
        int j = (i + 1) % m; float qx = px[i], qy = py[i], ex = px[j], ey = py[j];
        for (int t = 1; t <= 4; t++) {
          float uu = t / 4.f, a = (1 - uu) * (1 - uu), b = 2 * uu * (1 - uu), cc = uu * uu;
          float nx = a * cx + b * qx + cc * ex, ny = a * cy + b * qy + cc * ey;
          E.push_back({cx, cy, nx, ny}); cx = nx; cy = ny;
        }
        k++;
      }
      s = e + 1;
    }
  }
};
static bool fontFromOutlines() {
  TtfReader T; T.d = FONT_TTF; T.N = sizeof FONT_TTF;
  u32 nt = T.u16(4);
  for (u32 i = 0; i < nt; i++) {
    size_t r = 12 + 16 * i; if (r + 16 > T.N) break;
    size_t o = T.u32_(r + 8);
    if (!memcmp(T.d + r, "head", 4)) T.head = o; else if (!memcmp(T.d + r, "maxp", 4)) T.maxp = o;
    else if (!memcmp(T.d + r, "hhea", 4)) T.hhea = o; else if (!memcmp(T.d + r, "hmtx", 4)) T.hmtx = o;
    else if (!memcmp(T.d + r, "loca", 4)) T.loca = o; else if (!memcmp(T.d + r, "glyf", 4)) T.glyf = o;
    else if (!memcmp(T.d + r, "cmap", 4)) T.cmap = o;
  }
  if (!T.head || !T.maxp || !T.hhea || !T.hmtx || !T.loca || !T.glyf || !T.cmap) return false;
  int upem = (int)T.u16(T.head + 18), nhm = (int)T.u16(T.hhea + 34), asc = T.s16(T.hhea + 4);
  T.longLoca = T.s16(T.head + 50); T.ng = (int)T.u16(T.maxp + 4);
  u32 ncm = T.u16(T.cmap + 2);
  for (u32 i = 0; i < ncm; i++) {
    u32 pl = T.u16(T.cmap + 4 + 8 * i), en = T.u16(T.cmap + 6 + 8 * i); size_t o = T.cmap + T.u32_(T.cmap + 8 + 8 * i);
    if (T.u16(o) == 4 && (pl == 0 || (pl == 3 && en == 1))) T.sub = o;
  }
  if (!T.sub || upem <= 0) return false;
  static std::vector<TtfEdge> E[95]; int advU[95];
  for (int c = 0; c < 95; c++) {
    E[c].clear();
    int g = T.gidOf((u32)(c + 32));
    T.outline(g, 0, 0, E[c], 0);
    advU[c] = (int)T.u16(T.hmtx + 4 * (g < nhm ? g : nhm - 1));
  }
  // the font's pixel: the smallest pixels-per-em where every coordinate lands on a pixel line
  float px = 0;
  for (int k = 1; k <= 80 && px == 0; k++) {
    float cand = k <= 40 ? (float)upem / k : (float)asc / (k - 40);
    bool ok = cand > 4;
    auto near_ = [&](float v) { float q = v / cand; return fabsf(q - roundf(q)) * cand <= 2.5f; };
    for (int c = 0; c < 95 && ok; c++) {
      ok = near_((float)advU[c]);
      for (auto& e : E[c]) if (!near_(e.x0) || !near_(e.y0)) { ok = false; break; }
    }
    if (ok) px = cand;
  }
  if (px == 0) return false;
  int ascPx = (int)ceilf(asc / px - .01f);
  int top = 99, bot = -1, h = 0;
  for (int c = 0; c < 95; c++) {
    FI.adv[c] = tmax(1, tmin((int)lroundf(advU[c] / px), 31));
    int cx = (c % 16) * FA_CELL, cy = (c / 16) * FA_CELL;
    for (int r = 0; r < FA_CELL; r++) {
      float sy = (ascPx - r - .5f) * px;
      for (int i = 0; i < FA_CELL; i++) {
        float sx = (i + .5f) * px; int wnd = 0;
        for (auto& e : E[c]) {
          if ((e.y0 <= sy) == (e.y1 <= sy)) continue;
          float t = (sy - e.y0) / (e.y1 - e.y0), xx = e.x0 + t * (e.x1 - e.x0);
          if (xx > sx) wnd += e.y1 > e.y0 ? 1 : -1;
        }
        if (wnd) {
          fontAtlas[(cy + r) * FA_W + cx + i] = 255;
          h = tmax(h, r + 1);
          if (c == 'H' - 32) { top = tmin(top, r); bot = tmax(bot, r); }
        }
      }
    }
  }
  if (bot < top) return false;
  FI.h = h; FI.top = top; FI.base = bot + 1;
  return true;
}

static void fontBuild() {
  FI.h = 13; FI.top = 3; FI.base = 12;
  for (int c = 0; c < 96; c++) FI.adv[c] = 7;
  for (int y = 0; y < FA_CELL; y++) for (int x = 0; x < FA_CELL; x++) fontAtlas[(5 * FA_CELL + y) * FA_W + 15 * FA_CELL + x] = 255;
  if (fontFromOutlines()) return;
  memset(fontAtlas, 0, sizeof fontAtlas);   // (partial glyphs from a failed attempt)
  for (int y = 0; y < FA_CELL; y++) for (int x = 0; x < FA_CELL; x++) fontAtlas[(5 * FA_CELL + y) * FA_W + 15 * FA_CELL + x] = 255;
  const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF;
  auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; };
  auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
  wchar_t face[64] = {0};
  u32 nt = be16(4);
  for (u32 i = 0; i < nt; i++) {
    size_t r = 12 + 16 * i;
    if (r + 16 > N || memcmp(d + r, "name", 4)) continue;
    size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
    for (u32 k = 0; k < cnt; k++) {
      size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10);
      if (nid != 1) continue;
      size_t s = t + so + of; if (s + ln > N) continue;
      if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
      else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; }
    }
  }
  DWORD nf = 0;
  if (!face[0] || !AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf)) return;
  HFONT f = CreateFontW(-FONT_PX, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
  if (!f) return;
  HDC dc = CreateCompatibleDC(0);
  BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
  void* bits = 0;
  HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
  if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); return; }
  HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f);
  SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
  TEXTMETRICW tm; GetTextMetricsW(dc, &tm);
  FI.h = tmin((int)tm.tmHeight, 32);
  int top = 99, bot = 0;
  for (int c = 0; c < 95; c++) {
    memset(bits, 0, 64 * 64 * 4);
    wchar_t wc = (wchar_t)(c + 32);
    TextOutW(dc, 0, 0, &wc, 1); GdiFlush();
    SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz);
    int adv = tmin((int)sz.cx, 31), right = 0;
    const u32* p = (const u32*)bits;
    int cx = (c % 16) * FA_CELL, cy = (c / 16) * FA_CELL;
    for (int y = 0; y < 32; y++)
      for (int x = 0; x < 32; x++)
        if (p[y * 64 + x] & 0xffffff) {
          fontAtlas[(cy + y) * FA_W + cx + x] = 255;
          right = tmax(right, x + 1);
          if (c == 'H' - 32) { top = tmin(top, y); bot = tmax(bot, y); }
        }
    if (right) adv = tmax(adv, right + 1);   // wide glyphs (M, W) never run into the next one
    FI.adv[c] = adv;
  }
  if (top < bot) { FI.top = top; FI.base = bot + 1; }
  SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
}

// ---------------------------------------------------------------------------------------------------------------
// UI geometry (pixels, top-left origin), drawn last over everything.
struct UIV { float x, y, u, v; u32 c; };
static std::vector<UIV> ui;
static int uiK = 1;   // pixel scale for text
static inline u32 rgba(int r, int g, int b, int a = 255) { return (u32)r | (u32)g << 8 | (u32)b << 16 | (u32)a << 24; }
static void uiQuad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c) {
  UIV a = {x, y, u0, v0, c}, b = {x + w, y, u1, v0, c}, d = {x + w, y + h, u1, v1, c}, e = {x, y + h, u0, v1, c};
  ui.push_back(a); ui.push_back(b); ui.push_back(d); ui.push_back(a); ui.push_back(d); ui.push_back(e);
}
static void uiRect(float x, float y, float w, float h, u32 c) {
  float u = (15 * FA_CELL + 16) / (float)FA_W, v = (5 * FA_CELL + 16) / (float)FA_H;
  uiQuad(x, y, w, h, u, v, u, v, c);
}
// a line of text: the capitals plus room for descenders and a gap (unscaled pixels)
static int uiLineH() { return tmax(8, (FI.base - FI.top) + 4); }
static int textW(const char* s) {
  int w = 0;
  for (; *s; s++) { int c = (u8)*s - 32; if (c < 0 || c >= 95) c = '?' - 32; w += FI.adv[c]; }
  return w * uiK;
}
// y = top of the capitals
static float uiText(float x, float y, u32 col, const char* s, bool shadow = true) {
  x = floorf(x); y = floorf(y - FI.top * uiK);
  float x0 = x;
  for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
    float px = x0 + (pass ? 0 : uiK), py = y + (pass ? 0 : uiK);
    u32 c = pass ? col : rgba(0, 0, 0, (col >> 24) * 3 / 4);
    for (const char* p = s; *p; p++) {
      int ch = (u8)*p - 32; if (ch < 0 || ch >= 95) ch = '?' - 32;
      if (ch) {
        float u0 = (ch % 16) * FA_CELL / (float)FA_W, v0 = (ch / 16) * FA_CELL / (float)FA_H;
        float gw = (float)FI.adv[ch], gh = (float)FI.h;
        uiQuad(px, py, gw * uiK, gh * uiK, u0, v0, u0 + gw / FA_W, v0 + gh / FA_H, c);
      }
      px += FI.adv[ch] * uiK;
    }
  }
  return (float)textW(s);
}
static void uiTextf(float x, float y, u32 col, const char* fmt, ...) {
  char b[512]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
  uiText(x, y, col, b);
}

// ---------------------------------------------------------------------------------------------------------------
// Console
struct Console {
  bool open = false;
  std::vector<std::string> log, hist;
  std::string input;
  int histPos = -1;
  int scroll = 0;          // slider list scroll (rows)
  int logScroll = 0;
  int drag = -1;           // cvar being dragged
  double openedAt = 0;
  int menu = -1;           // the category shown (-1 = all of them, with the command line)
};
static Console con;

// ---------------------------------------------------------------------------------------------------------------
// Menus: every cvar category (group) is its own menu on an F key. F1..F10 and F12 for the first 11, the same with
// SHIFT for the rest (F11 stays fullscreen).
static const int MENU_KEYS = 11, MAX_MENUS = 3 * MENU_KEYS;
static const char* menuName[MAX_MENUS];
static int menuCount = 0;
static void menusBuild() {
  menuCount = 0;
  for (int i = 0; i < CV_COUNT && menuCount < MAX_MENUS; i++) {
    bool seen = false;
    for (int m = 0; m < menuCount; m++) if (!strcmp(menuName[m], CVDEF[i].group)) seen = true;
    if (!seen) menuName[menuCount++] = CVDEF[i].group;
  }
}
static void menuBind(int m, char* b, size_t n) {
  int s = m % MENU_KEYS, bank = m / MENU_KEYS;
  snprintf(b, n, "%sF%d", bank == 2 ? "CTRL+" : bank == 1 ? "SHIFT+" : "", s < 10 ? s + 1 : 12);
}
// virtual key + shift / ctrl -> menu, or -1
static int menuFromKey(WPARAM vk, bool shift, bool ctrl = false) {
  if (vk < VK_F1 || vk > VK_F12 || vk == VK_F11) return -1;
  int s = vk == VK_F12 ? 10 : (int)(vk - VK_F1);
  int m = s + (ctrl ? 2 * MENU_KEYS : shift ? MENU_KEYS : 0);
  return m < menuCount ? m : -1;
}
static int uiLineH();
static int bindRows() { return (menuCount + MENU_KEYS - 1) / MENU_KEYS; }
static float bindBarH() { return CV(show_binds) > 0.5f ? (float)(bindRows() * (uiLineH() + 2) + 8) * uiK : 0.f; }
// the binds along the bottom: one row per bank (F, SHIFT+F, CTRL+F). The open menu is highlighted.
static void bindBarDraw(int W, int H) {
  if (CV(show_binds) < 0.5f) return;
  int k = uiK;
  float bh = bindBarH(), y0 = H - bh;
  uiRect(0, y0, (float)W, bh, rgba(0, 0, 0, 150));
  for (int row = 0; row < bindRows(); row++) {
    // squeeze the gap to fit the width
    float total = 0; int cnt = 0;
    for (int m = row * MENU_KEYS; m < tmin(menuCount, (row + 1) * MENU_KEYS); m++) {
      char b[16]; menuBind(m, b, sizeof b);
      total += textW(b) + 4 * k + textW(menuName[m]); cnt++;
    }
    if (!cnt) continue;
    float gap = tmax(6.f * k, tmin(22.f * k, (W - 20.f * k - total) / tmax(1, cnt - 1)));
    float lh = (float)(uiLineH() + 2) * k;
    float x = 10.f * k, y = y0 + 5.f * k + row * lh + 2 * k;
    for (int m = row * MENU_KEYS; m < tmin(menuCount, (row + 1) * MENU_KEYS); m++) {
      char b[16]; menuBind(m, b, sizeof b);
      bool on = con.open && con.menu == m;
      float w = textW(b) + 4 * k + textW(menuName[m]);
      if (on) uiRect(x - 3 * k, y - 3 * k, w + 6 * k, lh, rgba(130, 190, 90, 120));
      x += uiText(x, y, rgba(255, 230, 140), b) + 4 * k;
      x += uiText(x, y, on ? rgba(255, 255, 255) : rgba(200, 210, 190), menuName[m]) + gap;
    }
  }
}
static bool wantQuit = false;
static void (*conSpawnBot)() = 0;
static void (*conPipeline)() = 0;
static void (*conGraph)() = 0;
static void (*conLens)() = 0;
static void (*conSensor)() = 0;
static void (*conCamera)() = 0;
static void (*conImage)() = 0;
static void (*conWipe)() = 0;
static void (*conChill)() = 0;
static void (*conWeather)() = 0;
static void (*conSky)() = 0;
static void (*conRefocus)() = 0;
static void (*conPreset)(const char* arg) = 0;

static void conPrint(const char* fmt, ...) {
  char b[512]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
  con.log.push_back(b);
  if (con.log.size() > 400) con.log.erase(con.log.begin(), con.log.begin() + 100);
  con.logScroll = 0;
}

static void conExec(const char* line) {
  char a0[64] = "", a1[64] = "";
  int n = sscanf(line, "%63s %63s", a0, a1);
  if (n <= 0) return;
  conPrint("> %s", line);
  if (!_stricmp(a0, "help")) {
    conPrint("commands: help, pipeline, graph, lens, sensor, camera, af, image, sky, weather, wipe, chill, presets [n], cvars [filter], reset [name|all], save, clear, bot, quit");
    conPrint("<cvar> shows it, <cvar> <value> sets it. Tab completes, up/down for history.");
    conPrint("Or drag the sliders on the right (wheel nudges, right click resets).");
  } else if (!_stricmp(a0, "cvars")) {
    for (int i = 0; i < CV_COUNT; i++) {
      if (n > 1 && !strstr(CVDEF[i].name, a1)) continue;
      char b[32]; cvFormat(i, b, sizeof b);
      conPrint("  %-20s %s", CVDEF[i].name, b);
    }
  } else if (!_stricmp(a0, "reset")) {
    if (n < 2 || !_stricmp(a1, "all")) { for (int i = 0; i < CV_COUNT; i++) cvSet(i, CVDEF[i].def); conPrint("everything back to defaults"); }
    else { int id = cvFind(a1); if (id < 0) conPrint("no cvar %s", a1); else { cvSet(id, CVDEF[id].def); char b[32]; cvFormat(id, b, sizeof b); conPrint("%s = %s", CVDEF[id].name, b); } }
  } else if (!_stricmp(a0, "save")) { cvSave(); conPrint("saved touchgrass.cfg"); }
  else if (!_stricmp(a0, "clear")) con.log.clear();
  else if (!_stricmp(a0, "quit") || !_stricmp(a0, "exit")) wantQuit = true;
  else if (!_stricmp(a0, "pipeline")) { if (conPipeline) conPipeline(); }
  else if (!_stricmp(a0, "graph")) { if (conGraph) conGraph(); }
  else if (!_stricmp(a0, "lens")) { if (conLens) conLens(); }
  else if (!_stricmp(a0, "sensor")) { if (conSensor) conSensor(); }
  else if (!_stricmp(a0, "camera")) { if (conCamera) conCamera(); }
  else if (!_stricmp(a0, "image")) { if (conImage) conImage(); }
  else if (!_stricmp(a0, "wipe")) { if (conWipe) conWipe(); conPrint("lens wiped"); }
  else if (!_stricmp(a0, "chill")) { if (conChill) conChill(); conPrint("the camera is 15 C colder than the air (as if brought out of air conditioning)"); }
  else if (!_stricmp(a0, "weather")) { if (conWeather) conWeather(); }
  else if (!_stricmp(a0, "sky")) { if (conSky) conSky(); }
  else if (!_stricmp(a0, "af")) { if (conRefocus) conRefocus(); conPrint("autofocus restarted"); }
  else if (!_stricmp(a0, "bot")) { if (conSpawnBot) conSpawnBot(); conPrint("bot respawned in front of you"); }
  else if (!_stricmp(a0, "preset") || !_stricmp(a0, "presets")) { if (conPreset) conPreset(n > 1 ? a1 : ""); }
  else {
    int id = cvFind(a0);
    if (id < 0) { conPrint("unknown command %s (try help)", a0); return; }
    if (n > 1) cvSet(id, (float)atof(a1));
    const CvarDef& d = CVDEF[id];
    char b[32], df[32]; cvFormat(id, b, sizeof b);
    float keep = cv[id]; cv[id] = d.def; cvFormat(id, df, sizeof df); cv[id] = keep;
    conPrint("%s = %s  (default %s, %g..%g)  %s", d.name, b, df, d.lo, d.hi, d.help);
  }
}

static void conComplete() {
  std::vector<int> m;
  for (int i = 0; i < CV_COUNT; i++) if (!_strnicmp(CVDEF[i].name, con.input.c_str(), con.input.size())) m.push_back(i);
  if (m.empty()) return;
  if (m.size() == 1) { con.input = std::string(CVDEF[m[0]].name) + " "; return; }
  std::string pre = CVDEF[m[0]].name;
  for (int id : m) { size_t k = 0; while (k < pre.size() && CVDEF[id].name[k] == pre[k]) k++; pre.resize(k); }
  if (pre.size() > con.input.size()) con.input = pre;
  else { std::string s; for (int id : m) { s += CVDEF[id].name; s += "  "; } conPrint("%s", s.c_str()); }
}

static void conChar(unsigned c) {
  if (c == '`' || c == '~') return;
  if (c == '\r') { if (!con.input.empty()) { con.hist.push_back(con.input); conExec(con.input.c_str()); } con.input.clear(); con.histPos = -1; return; }
  if (c == '\b') { if (!con.input.empty()) con.input.pop_back(); return; }
  if (c == '\t') { conComplete(); return; }
  if (c >= 32 && c < 127 && con.input.size() < 120) con.input += (char)c;
}
static void conKey(WPARAM k) {
  if (k == VK_UP && !con.hist.empty()) {
    con.histPos = con.histPos < 0 ? (int)con.hist.size() - 1 : tmax(0, con.histPos - 1);
    con.input = con.hist[con.histPos];
  } else if (k == VK_DOWN && con.histPos >= 0) {
    con.histPos++;
    if (con.histPos >= (int)con.hist.size()) { con.histPos = -1; con.input.clear(); } else con.input = con.hist[con.histPos];
  } else if (k == VK_PRIOR) con.logScroll += 5;
  else if (k == VK_NEXT) con.logScroll = tmax(0, con.logScroll - 5);
}

// Mouse state handed in by the window code (pixels).
struct UiMouse { float x, y; bool down, pressed, rpressed; int wheel; };

static void conDraw(int W, int H, const UiMouse& m, double now, const char* stats) {
  int k = uiK, LH = uiLineH() * k;
  H -= (int)bindBarH();   // the key binds keep the bottom of the screen
  // ---- slider panel, right side, full height
  static float longest = 0;   // the widest cvar name, so names never run into their sliders
  if (longest <= 0) for (int i = 0; i < CV_COUNT; i++) longest = tmax(longest, (float)textW(CVDEF[i].name) / uiK);
  float nameW = (longest + 10.f) * k, valW = (float)textW("51200") + 12.f * k;
  float PW = tmin(W * 0.5f, nameW + valW + 300.f * k), px = W - PW;
  uiRect(px, 0, PW, (float)H, rgba(8, 12, 8, 215));
  uiRect(px, 0, (float)k, (float)H, rgba(120, 170, 90, 200));
  float bx = px + 12 * k + nameW, bw = PW - nameW - valW - 30 * k;
  int rowH = LH + 3 * k;
  // rows: group headers + cvars
  struct Row { int id; const char* hdr; };
  static std::vector<Row> rows;
  rows.clear();
  const char* g = "";
  const char* only = con.menu >= 0 && con.menu < menuCount ? menuName[con.menu] : 0;
  for (int i = 0; i < CV_COUNT; i++) {
    if (only) { if (!strcmp(only, CVDEF[i].group)) rows.push_back({i, 0}); continue; }
    if (strcmp(g, CVDEF[i].group)) { g = CVDEF[i].group; rows.push_back({-1, g}); }
    rows.push_back({i, 0});
  }
  float top = 10.f * k + LH + 8 * k;
  int vis = (int)((H - top - 40 * k) / rowH);
  int maxScroll = tmax(0, (int)rows.size() - vis);
  bool overPanel = m.x >= px;
  if (overPanel && m.wheel && con.drag < 0) {
    // wheel over a slider nudges it, anywhere else scrolls the list
    int r = (int)((m.y - top) / rowH) + con.scroll;
    bool onBar = m.x >= bx - 4 * k && m.x <= bx + bw + valW && r >= 0 && r < (int)rows.size() && rows[r].id >= 0 && m.y >= top;
    if (onBar) { int id = rows[r].id; cvSet(id, cv[id] + CVDEF[id].step * (m.wheel > 0 ? 1 : -1)); }
    else con.scroll = tmax(0, tmin(maxScroll, con.scroll - m.wheel * 3));
  }
  con.scroll = tmin(con.scroll, maxScroll);
  {
    char title[48] = "SETTINGS";
    if (only) { char b[16]; menuBind(con.menu, b, sizeof b); snprintf(title, sizeof title, "%s  %s", only, b); }
    float tw = uiText(px + 12 * k, 10.f * k, rgba(200, 240, 160), title);
    uiText(px + 12 * k + tw + textW("  "), 10.f * k, rgba(140, 160, 130), "drag, wheel to nudge, right click resets");
  }
  if (!m.down) con.drag = -1;
  int hover = -1;
  for (int r = con.scroll; r < (int)rows.size() && r < con.scroll + vis; r++) {
    float y = top + (r - con.scroll) * rowH;
    if (rows[r].id < 0) { uiText(px + 12 * k, y + 3 * k, rgba(200, 240, 160), rows[r].hdr); continue; }
    int id = rows[r].id;
    const CvarDef& d = CVDEF[id];
    bool rowHover = overPanel && m.y >= y && m.y < y + rowH;
    if (rowHover) { hover = id; uiRect(px + 4 * k, y, PW - 8 * k, (float)rowH, rgba(255, 255, 255, 18)); }
    bool changed = cv[id] != d.def;
    uiText(px + 12 * k, y + 3 * k, changed ? rgba(255, 230, 140) : rgba(220, 225, 215), d.name);
    float t = (cv[id] - d.lo) / (d.hi - d.lo);
    float by = y + rowH * 0.5f - 2 * k;
    uiRect(bx, by, bw, 4.f * k, rgba(60, 70, 60, 255));
    uiRect(bx, by, bw * t, 4.f * k, con.drag == id ? rgba(255, 230, 140) : rgba(130, 190, 90));
    float dt = (d.def - d.lo) / (d.hi - d.lo);
    uiRect(bx + bw * dt - k * 0.5f, by - 2 * k, (float)k, 8.f * k, rgba(255, 255, 255, 90));
    uiRect(bx + bw * t - 2 * k, by - 3 * k, 4.f * k, 10.f * k, rgba(240, 240, 230));
    char b[32]; cvFormat(id, b, sizeof b);
    uiText(px + PW - 12 * k - textW(b), y + 3 * k, rgba(220, 225, 215), b);
    if (rowHover && m.pressed && m.x >= bx - 6 * k && m.x <= bx + bw + 6 * k) con.drag = id;
    if (rowHover && m.rpressed) cvSet(id, d.def);
  }
  if (con.drag >= 0) {
    const CvarDef& d = CVDEF[con.drag];
    float t = tmax(0.f, tmin(1.f, (m.x - bx) / bw));
    float v = d.lo + t * (d.hi - d.lo);
    v = roundf(v / d.step) * d.step;
    cvSet(con.drag, v);
  }
  // help line for the hovered cvar
  int showId = con.drag >= 0 ? con.drag : hover;
  if (showId >= 0) {
    uiRect(px, H - 30.f * k, PW, 30.f * k, rgba(0, 0, 0, 160));
    uiText(px + 12 * k, H - 21.f * k, rgba(200, 210, 190), CVDEF[showId].help);
  }
  if (maxScroll > 0) {
    float sh = (H - top - 40 * k) * vis / (float)rows.size();
    float sy = top + (H - top - 40 * k - sh) * con.scroll / (float)maxScroll;
    uiRect(W - 4.f * k, sy, 2.f * k, sh, rgba(130, 190, 90, 160));
  }

  // ---- command line, top left (the full console only; a menu is just its sliders)
  if (only) return;
  float cw = px - 20.f * k, ch = tmin((float)H * 0.45f, 26.f * LH);
  uiRect(0, 0, cw, ch, rgba(8, 12, 8, 200));
  uiRect(0, ch, cw, (float)k, rgba(120, 170, 90, 200));
  int lines = (int)((ch - LH * 2.5f) / LH);
  int maxLS = tmax(0, (int)con.log.size() - lines);
  if (!overPanel && m.wheel && m.y < ch) con.logScroll = tmax(0, tmin(maxLS, con.logScroll + m.wheel * 3));
  con.logScroll = tmin(con.logScroll, maxLS);
  int first = tmax(0, (int)con.log.size() - lines - con.logScroll);
  for (int i = 0; i < lines && first + i < (int)con.log.size(); i++) {
    const std::string& s = con.log[first + i];
    uiText(10.f * k, 8.f * k + i * LH, s.size() > 1 && s[0] == '>' ? rgba(170, 200, 150) : rgba(220, 225, 215), s.c_str());
  }
  float iy = ch - LH - 6.f * k;
  uiText(10.f * k, iy, rgba(255, 230, 140), "]");
  float tw = uiText(10.f * k + textW("] "), iy, rgba(255, 255, 255), con.input.c_str());
  if (fmod(now, 1000.0) < 550) uiRect(10.f * k + textW("] ") + tw + k, iy - k, 6.f * k, 11.f * k, rgba(255, 255, 255, 200));
  if (stats && stats[0]) uiText(cw - 10.f * k - textW(stats), iy, rgba(140, 160, 130), stats);
}
