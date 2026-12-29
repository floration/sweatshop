#include "ubx/host/config.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "ubx/core/color.h"
#include "ubx/core/hash.h"

namespace ubx {

namespace {

enum class Kind { Double, Int, Uint };

struct Field {
    const char* name;
    Kind kind;
    void* ptr;
    int count;
};

std::vector<Field> fields(Config& c) {
    return {
        {"seed", Kind::Uint, &c.seed, 1},
        {"altitude_m", Kind::Double, &c.altitude_m, 1},
        {"planet_radius_km", Kind::Double, &c.planet_radius_km, 1},
        {"atmosphere_height_km", Kind::Double, &c.atmosphere_height_km, 1},
        {"ground_albedo", Kind::Double, &c.ground_albedo, 1},
        {"sun_elevation_deg", Kind::Double, &c.sun_elevation_deg, 1},
        {"sun_azimuth_deg", Kind::Double, &c.sun_azimuth_deg, 1},
        {"sun_temperature_k", Kind::Double, &c.sun_temperature_k, 1},
        {"sun_illuminance_lux", Kind::Double, &c.sun_illuminance_lux, 1},
        {"sun_angular_radius_deg", Kind::Double, &c.sun_angular_radius_deg, 1},
        {"rayleigh_scatter", Kind::Double, c.rayleigh_scatter, 3},
        {"rayleigh_scale_height_km", Kind::Double, &c.rayleigh_scale_height_km, 1},
        {"mie_scatter", Kind::Double, &c.mie_scatter, 1},
        {"mie_absorb", Kind::Double, &c.mie_absorb, 1},
        {"mie_scale_height_km", Kind::Double, &c.mie_scale_height_km, 1},
        {"mie_g", Kind::Double, &c.mie_g, 1},
        {"ozone_absorb", Kind::Double, c.ozone_absorb, 3},
        {"ozone_center_km", Kind::Double, &c.ozone_center_km, 1},
        {"ozone_halfwidth_km", Kind::Double, &c.ozone_halfwidth_km, 1},
        {"multiscatter", Kind::Double, &c.multiscatter, 1},
        {"airglow_nits", Kind::Double, &c.airglow_nits, 1},
        {"gal_observer_radius_pc", Kind::Double, &c.gal_observer_radius_pc, 1},
        {"gal_observer_height_pc", Kind::Double, &c.gal_observer_height_pc, 1},
        {"gal_observer_azimuth_deg", Kind::Double, &c.gal_observer_azimuth_deg, 1},
        {"gal_center_altitude_deg", Kind::Double, &c.gal_center_altitude_deg, 1},
        {"gal_center_azimuth_deg", Kind::Double, &c.gal_center_azimuth_deg, 1},
        {"gal_plane_tilt_deg", Kind::Double, &c.gal_plane_tilt_deg, 1},
        {"gal_max_distance_pc", Kind::Double, &c.gal_max_distance_pc, 1},
        {"disk_scale_length_pc", Kind::Double, &c.disk_scale_length_pc, 1},
        {"disk_scale_height_pc", Kind::Double, &c.disk_scale_height_pc, 1},
        {"disk_local_density", Kind::Double, &c.disk_local_density, 1},
        {"thick_disk_ratio", Kind::Double, &c.thick_disk_ratio, 1},
        {"thick_disk_scale_height_pc", Kind::Double, &c.thick_disk_scale_height_pc, 1},
        {"disk_temperature_k", Kind::Double, &c.disk_temperature_k, 1},
        {"young_temperature_k", Kind::Double, &c.young_temperature_k, 1},
        {"disk_truncation_pc", Kind::Double, &c.disk_truncation_pc, 1},
        {"bulge_scale_pc", Kind::Double, &c.bulge_scale_pc, 1},
        {"bulge_flattening", Kind::Double, &c.bulge_flattening, 1},
        {"bulge_central_density", Kind::Double, &c.bulge_central_density, 1},
        {"bulge_temperature_k", Kind::Double, &c.bulge_temperature_k, 1},
        {"arm_count", Kind::Double, &c.arm_count, 1},
        {"arm_pitch_deg", Kind::Double, &c.arm_pitch_deg, 1},
        {"arm_contrast", Kind::Double, &c.arm_contrast, 1},
        {"arm_width", Kind::Double, &c.arm_width, 1},
        {"arm_phase_deg", Kind::Double, &c.arm_phase_deg, 1},
        {"young_fraction", Kind::Double, &c.young_fraction, 1},
        {"halpha_strength", Kind::Double, &c.halpha_strength, 1},
        {"dust_scale_length_pc", Kind::Double, &c.dust_scale_length_pc, 1},
        {"dust_scale_height_pc", Kind::Double, &c.dust_scale_height_pc, 1},
        {"dust_extinction_per_pc", Kind::Double, &c.dust_extinction_per_pc, 1},
        {"dust_clumpiness", Kind::Double, &c.dust_clumpiness, 1},
        {"dust_feature_pc", Kind::Double, &c.dust_feature_pc, 1},
        {"dust_arm_contrast", Kind::Double, &c.dust_arm_contrast, 1},
        {"diffuse_light_scale", Kind::Double, &c.diffuse_light_scale, 1},
        {"star_limiting_mag", Kind::Double, &c.star_limiting_mag, 1},
        {"star_count_mag65", Kind::Double, &c.star_count_mag65, 1},
        {"star_mag_slope", Kind::Double, &c.star_mag_slope, 1},
        {"star_brightest_mag", Kind::Double, &c.star_brightest_mag, 1},
        {"star_height_pc", Kind::Double, &c.star_height_pc, 1},
        {"star_psf_px", Kind::Double, &c.star_psf_px, 1},
        {"view_steps", Kind::Int, &c.view_steps, 1},
        {"light_steps", Kind::Int, &c.light_steps, 1},
        {"galaxy_steps", Kind::Int, &c.galaxy_steps, 1},
    };
}

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

}  // namespace

bool set_config_value(Config& cfg, const std::string& key, const std::string& value, std::string& err) {
    for (const Field& f : fields(cfg)) {
        if (key != f.name) continue;
        std::string v = value;
        for (char& ch : v)
            if (ch == ',') ch = ' ';
        std::istringstream is(v);
        for (int i = 0; i < f.count; ++i) {
            double d;
            if (!(is >> d)) {
                err = "'" + key + "' expects " + std::to_string(f.count) + " number(s), got '" + value + "'";
                return false;
            }
            if (f.kind == Kind::Double) static_cast<double*>(f.ptr)[i] = d;
            if (f.kind == Kind::Int) static_cast<int*>(f.ptr)[i] = int(d);
            if (f.kind == Kind::Uint) static_cast<uint32_t*>(f.ptr)[i] = uint32_t(d);
        }
        return true;
    }
    err = "unknown key '" + key + "'";
    return false;
}

bool load_config(const std::string& path, Config& cfg, std::string& err) {
    std::ifstream in(path);
    if (!in) {
        err = "cannot open " + path;
        return false;
    }
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        size_t hash = line.find('#');
        if (hash != std::string::npos) line = line.substr(0, hash);
        line = trim(line);
        if (line.empty()) continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) {
            err = path + ":" + std::to_string(lineNo) + ": expected key = value";
            return false;
        }
        std::string e;
        if (!set_config_value(cfg, trim(line.substr(0, eq)), trim(line.substr(eq + 1)), e)) {
            err = path + ":" + std::to_string(lineNo) + ": " + e;
            return false;
        }
    }
    return true;
}

std::string dump_config(const Config& cfgIn) {
    Config cfg = cfgIn;
    std::ostringstream os;
    os.precision(9);
    for (const Field& f : fields(cfg)) {
        os << f.name << " =";
        for (int i = 0; i < f.count; ++i) {
            if (f.kind == Kind::Double) os << ' ' << static_cast<double*>(f.ptr)[i];
            if (f.kind == Kind::Int) os << ' ' << static_cast<int*>(f.ptr)[i];
            if (f.kind == Kind::Uint) os << ' ' << static_cast<uint32_t*>(f.ptr)[i];
        }
        os << '\n';
    }
    return os.str();
}

namespace {

struct D3 {
    double x, y, z;
};
D3 d3(double x, double y, double z) { return {x, y, z}; }
D3 sub(D3 a, D3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
D3 mul(D3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
double dotd(D3 a, D3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
D3 crossd(D3 a, D3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
D3 normd(D3 a) { return mul(a, 1.0 / std::sqrt(dotd(a, a))); }
// Local frame: +Y up, azimuth 0 = -Z, azimuth 90 = +X.
D3 altaz(double altDeg, double azDeg) {
    const double k = 3.14159265358979 / 180.0;
    double ca = std::cos(altDeg * k);
    return {ca * std::sin(azDeg * k), std::sin(altDeg * k), -ca * std::cos(azDeg * k)};
}
vec4 v4(D3 a, double w) { return vec4(float(a.x), float(a.y), float(a.z), float(w)); }

}  // namespace

UbxParams pack_params(const Config& c, double pixelAngle) {
    const double deg = 3.14159265358979 / 180.0;
    UbxParams P;
    P.seed = uvec4(c.seed, ubx_pcg(c.seed ^ 0x9e3779b9u), ubx_pcg(c.seed ^ 0x85ebca6bu), ubx_pcg(c.seed ^ 0xc2b2ae35u));

    const double Rg = c.planet_radius_km * 1000.0;
    const double Rt = Rg + c.atmosphere_height_km * 1000.0;
    P.observer = vec4(float(c.altitude_m), float(Rg), float(Rt), float(c.ground_albedo));

    D3 sun = altaz(c.sun_elevation_deg, c.sun_azimuth_deg);
    P.sunDir = v4(sun, c.sun_angular_radius_deg * deg);
    vec3 sunRgb = ubx_blackbody_rgb(float(c.sun_temperature_k)) * float(c.sun_illuminance_lux);
    P.sunIlluminance = vec4(sunRgb, float(c.sun_temperature_k));

    P.rayleigh = vec4(float(c.rayleigh_scatter[0]), float(c.rayleigh_scatter[1]), float(c.rayleigh_scatter[2]),
                      float(c.rayleigh_scale_height_km * 1000.0));
    P.mie = vec4(float(c.mie_scatter), float(c.mie_absorb), float(c.mie_scale_height_km * 1000.0), float(c.mie_g));
    P.ozone = vec4(float(c.ozone_absorb[0]), float(c.ozone_absorb[1]), float(c.ozone_absorb[2]),
                   float(c.ozone_center_km * 1000.0));
    P.atmoMisc = vec4(float(c.ozone_halfwidth_km * 1000.0), float(c.multiscatter), float(c.airglow_nits), 0.0f);

    // Galactic frame: galactic centre at origin, observer on +X (rotated by azimuth), +Z = NGP.
    D3 toCenter = altaz(c.gal_center_altitude_deg, c.gal_center_azimuth_deg);
    D3 up = d3(0, 1, 0);
    D3 ref = sub(up, mul(toCenter, dotd(up, toCenter)));
    if (dotd(ref, ref) < 1e-8) ref = sub(d3(0, 0, -1), mul(toCenter, dotd(d3(0, 0, -1), toCenter)));
    ref = normd(ref);
    D3 side = crossd(toCenter, ref);
    double tilt = c.gal_plane_tilt_deg * deg;
    D3 ngp = normd(sub(mul(ref, std::cos(tilt)), mul(side, std::sin(tilt))));
    // In galactocentric coordinates the direction to the centre is -X' where X'
    // is the observer's radial direction; rotate by the observer azimuth.
    double oa = c.gal_observer_azimuth_deg * deg;
    D3 radial = mul(toCenter, -1.0);         // local vector that maps to galactic (cos oa, sin oa, 0)
    D3 tangential = crossd(ngp, radial);     // maps to (-sin oa, cos oa, 0)
    // Rows of the local->galactic matrix: galactic X = cos*radial - sin*tangential, etc.
    D3 gx = sub(mul(radial, std::cos(oa)), mul(tangential, std::sin(oa)));
    D3 gy = d3(radial.x * std::sin(oa) + tangential.x * std::cos(oa), radial.y * std::sin(oa) + tangential.y * std::cos(oa),
               radial.z * std::sin(oa) + tangential.z * std::cos(oa));
    P.galBasisX = v4(gx, 0);
    P.galBasisY = v4(gy, 0);
    P.galBasisZ = v4(ngp, 0);
    P.galObserver = vec4(float(c.gal_observer_radius_pc * std::cos(oa)), float(c.gal_observer_radius_pc * std::sin(oa)),
                         float(c.gal_observer_height_pc), float(c.gal_max_distance_pc));

    P.galDisk = vec4(float(c.disk_scale_length_pc), float(c.disk_scale_height_pc), float(c.disk_local_density),
                     float(c.thick_disk_ratio));
    P.galDisk2 = vec4(float(c.thick_disk_scale_height_pc), float(c.disk_temperature_k), float(c.young_temperature_k),
                      float(c.disk_truncation_pc));
    // bulge density is given at the centre; disk density at the observer radius
    P.galBulge = vec4(float(c.bulge_scale_pc), float(c.bulge_flattening), float(c.bulge_central_density),
                      float(c.bulge_temperature_k));
    P.galArms = vec4(float(c.arm_count), float(c.arm_pitch_deg * deg), float(c.arm_contrast), float(c.arm_width));
    P.galArms2 = vec4(float(c.arm_phase_deg * deg), float(c.young_fraction), float(c.halpha_strength), 0.0f);
    P.galDust = vec4(float(c.dust_scale_length_pc), float(c.dust_scale_height_pc), float(c.dust_extinction_per_pc),
                     float(c.dust_clumpiness));
    P.galDust2 = vec4(float(c.dust_feature_pc), float(c.dust_arm_contrast), float(c.diffuse_light_scale), 0.0f);

    // Stars: whole-sky count -> per steradian; concentration distance grows with depth.
    const double fourPi = 4.0 * 3.14159265358979;
    double perSr65 = c.star_count_mag65 / fourPi;
    double D = 300.0 * std::pow(10.0, 0.2 * (c.star_limiting_mag - 6.0));
    double h = c.star_height_pc;
    // sky average of the column function over |sin b| uniform in [0,1]
    double avg = 0.0;
    const int N = 4096;
    for (int i = 0; i < N; ++i) {
        double x = (i + 0.5) / N;
        double a = D * x / h;
        avg += (a < 1e-3) ? D : (h / x) * (1.0 - std::exp(-a));
    }
    avg /= N;
    double total = c.star_count_mag65 * std::pow(10.0, c.star_mag_slope * (c.star_limiting_mag - 6.5));
    double G = std::ceil(std::sqrt(total / (6.0 * 1.5)));
    if (G < 1) G = 1;
    P.stars = vec4(float(c.star_limiting_mag), float(perSr65), float(c.star_mag_slope), float(c.star_brightest_mag));
    P.stars2 = vec4(float(G), float(1.0 / avg), float(D), float(h));

    double sigma = c.star_psf_px * pixelAngle;
    P.render = vec4(float(c.view_steps), float(c.light_steps), float(c.galaxy_steps), float(sigma));
    return P;
}

}  // namespace ubx
