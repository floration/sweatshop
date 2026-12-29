// Human-facing scene configuration and its packing into the GPU/CPU UbxParams.
//
// A scene file is plain text: `key = value` lines, `#` comments, vectors as
// space- or comma-separated numbers. Unknown keys are reported, not ignored.
// Every key has a physically-motivated default (Earth, Milky Way, mag-9 sky),
// so an empty file is a valid scene.
#pragma once
#include <string>
#include <vector>

#include "../core/params.h"

namespace ubx {

struct Config {
    // --- identity ---
    uint32_t seed = 1;

    // --- observer & planet ---
    double altitude_m = 2.0;
    double planet_radius_km = 6360.0;
    double atmosphere_height_km = 100.0;  // 0 = airless body
    double ground_albedo = 0.3;

    // --- sun ---
    double sun_elevation_deg = 25.0;
    double sun_azimuth_deg = 0.0;  // 0 = -Z (forward), 90 = +X
    double sun_temperature_k = 5772.0;
    double sun_illuminance_lux = 128000.0;  // at top of atmosphere
    double sun_angular_radius_deg = 0.2666;

    // --- atmosphere (Earth, after Hillaire 2020 / Bruneton 2017) ---
    double rayleigh_scatter[3] = {5.802e-6, 13.558e-6, 33.1e-6};
    double rayleigh_scale_height_km = 8.0;
    double mie_scatter = 3.996e-6;
    double mie_absorb = 0.444e-6;
    double mie_scale_height_km = 1.2;
    double mie_g = 0.8;
    double ozone_absorb[3] = {0.650e-6, 1.881e-6, 0.085e-6};
    double ozone_center_km = 25.0;
    double ozone_halfwidth_km = 15.0;
    double multiscatter = 1.0;
    double airglow_nits = 3e-5;  // zenith; natural airglow is ~2-6e-5 cd/m^2

    // --- galaxy (Milky Way-like) ---
    double gal_observer_radius_pc = 8200.0;
    double gal_observer_height_pc = 20.0;
    double gal_observer_azimuth_deg = 0.0;  // position around the disk (rotates arm phase relative to us)
    double gal_center_altitude_deg = 25.0;  // where the galactic centre sits in the local sky
    double gal_center_azimuth_deg = 200.0;
    double gal_plane_tilt_deg = 60.0;       // roll of the galactic plane around the centre direction
    double gal_max_distance_pc = 40000.0;
    double disk_scale_length_pc = 2600.0;
    double disk_scale_height_pc = 300.0;
    double disk_local_density = 0.05;  // Lsun/pc^3 at the observer's radius, in the plane
    double thick_disk_ratio = 0.12;
    double thick_disk_scale_height_pc = 900.0;
    double disk_temperature_k = 5000.0;
    double young_temperature_k = 12000.0;
    double disk_truncation_pc = 15000.0;
    double bulge_scale_pc = 500.0;
    double bulge_flattening = 0.6;
    double bulge_central_density = 10.0;
    double bulge_temperature_k = 4300.0;
    double arm_count = 4.0;
    double arm_pitch_deg = 12.0;
    double arm_contrast = 1.5;
    double arm_width = 0.12;
    double arm_phase_deg = 0.0;
    double young_fraction = 0.1;
    double halpha_strength = 0.5;
    double dust_scale_length_pc = 3200.0;
    double dust_scale_height_pc = 120.0;
    double dust_extinction_per_pc = 0.0009;  // A_V (mag) per pc locally
    double dust_clumpiness = 0.6;
    double dust_feature_pc = 150.0;
    double dust_arm_contrast = 1.5;
    double diffuse_light_scale = 0.8;  // fraction of starlight not already drawn as resolved stars

    // --- resolved stars ---
    double star_limiting_mag = 9.0;
    double star_count_mag65 = 9100.0;  // whole-sky count brighter than mag 6.5
    double star_mag_slope = 0.44;      // d log10 N / d m
    double star_brightest_mag = -1.5;
    double star_height_pc = 250.0;
    double star_psf_px = 0.8;          // PSF sigma in output pixels

    // --- quality ---
    int view_steps = 32;
    int light_steps = 8;
    int galaxy_steps = 96;
};

// Parse a scene file into cfg. Returns false and fills err on failure.
bool load_config(const std::string& path, Config& cfg, std::string& err);
// Apply one `key = value` assignment (also used for command-line overrides).
bool set_config_value(Config& cfg, const std::string& key, const std::string& value, std::string& err);
// List of all keys with their current values, in scene-file syntax.
std::string dump_config(const Config& cfg);

// Pack into the shared parameter block. pixel_angle_rad sets the star PSF size.
UbxParams pack_params(const Config& cfg, double pixel_angle_rad);

}  // namespace ubx
