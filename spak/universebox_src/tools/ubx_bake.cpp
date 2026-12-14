// ubx_bake: CPU reference baker and image comparison tool.
//
//   ubx_bake [scene.ubx] [options]
//     -o, --out PATH         output file (.hdr / .exr); cube mode appends _px.._nz
//     -H, --height N         equirect height (width = 2N) or cube face size (default 1024)
//     --cube                 bake 6 cube faces instead of an equirect map
//     --ss N                 NxN supersampling (default 1)
//     --threads N            worker threads (default: all cores)
//     --layers MASK          1 atmo | 2 sun | 4 galaxy | 8 stars | 16 ground (default 31)
//     --set key=value        override any scene key (repeatable)
//     --preview EV100        also write a tonemapped .ppm next to the output
//     --dump                 print the full resolved scene and exit
//   ubx_bake --compare a.hdr b.hdr [tolerance]
//     reports relative RMS / max error; exit code 1 if RMS exceeds tolerance (default 0.01)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "ubx/host/bake.h"

using namespace ubx;

static int usage() {
    std::fprintf(stderr,
                 "usage: ubx_bake [scene.ubx] [-o out.hdr|.exr] [-H height] [--cube] [--ss N]\n"
                 "                [--threads N] [--layers MASK] [--set key=value]... [--preview EV100] [--dump]\n"
                 "       ubx_bake --compare a.hdr b.hdr [tolerance]\n");
    return 2;
}

static int compare(const std::string& a, const std::string& b, double tol) {
    ImageF A, B;
    std::string err;
    if (!read_hdr(a, A, err) || !read_hdr(b, B, err)) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 2;
    }
    if (A.width != B.width || A.height != B.height) {
        std::fprintf(stderr, "size mismatch: %dx%d vs %dx%d\n", A.width, A.height, B.width, B.height);
        return 2;
    }
    double se = 0.0, sr = 0.0, maxRel = 0.0;
    size_t n = A.rgb.size(), bad = 0;
    for (size_t i = 0; i < n; ++i) {
        double d = double(A.rgb[i]) - B.rgb[i];
        double ref = std::fabs(double(A.rgb[i])) + std::fabs(double(B.rgb[i]));
        se += d * d;
        sr += double(A.rgb[i]) * A.rgb[i];
        if (ref > 0) {
            double rel = 2.0 * std::fabs(d) / ref;
            if (rel > maxRel) maxRel = rel;
            if (rel > 0.05) ++bad;
        }
    }
    double rms = std::sqrt(se / std::fmax(sr, 1e-30));
    std::printf("relative RMS error %.6f, max per-channel relative error %.4f, channels >5%% off: %zu of %zu\n", rms,
                maxRel, bad, n);
    return rms <= tol ? 0 : 1;
}

static std::string with_suffix(const std::string& path, const std::string& suffix) {
    size_t dot = path.find_last_of('.');
    if (dot == std::string::npos) return path + suffix;
    return path.substr(0, dot) + suffix + path.substr(dot);
}

static std::string preview_path(const std::string& path) {
    size_t dot = path.find_last_of('.');
    return (dot == std::string::npos ? path : path.substr(0, dot)) + "_preview.ppm";
}

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (!args.empty() && args[0] == "--compare") {
        if (args.size() < 3) return usage();
        return compare(args[1], args[2], args.size() > 3 ? std::atof(args[3].c_str()) : 0.01);
    }

    Config cfg;
    std::string out = "sky.hdr";
    int height = 1024;
    bool cube = false, dump = false, preview = false;
    float previewEv = 0.0f;
    BakeOptions opt;
    std::string err;

    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= args.size()) {
                std::fprintf(stderr, "missing value after %s\n", a.c_str());
                std::exit(2);
            }
            return args[++i];
        };
        if (a == "-o" || a == "--out") out = next();
        else if (a == "-H" || a == "--height") height = std::atoi(next().c_str());
        else if (a == "--cube") cube = true;
        else if (a == "--ss") opt.supersample = std::atoi(next().c_str());
        else if (a == "--threads") opt.threads = std::atoi(next().c_str());
        else if (a == "--layers") opt.layers = uint32_t(std::strtoul(next().c_str(), nullptr, 0));
        else if (a == "--dump") dump = true;
        else if (a == "--preview") {
            preview = true;
            previewEv = float(std::atof(next().c_str()));
        } else if (a == "--set") {
            std::string kv = next();
            size_t eq = kv.find('=');
            if (eq == std::string::npos || !set_config_value(cfg, kv.substr(0, eq), kv.substr(eq + 1), err)) {
                std::fprintf(stderr, "--set %s: %s\n", kv.c_str(), err.empty() ? "expected key=value" : err.c_str());
                return 2;
            }
        } else if (!a.empty() && a[0] == '-') {
            return usage();
        } else if (!load_config(a, cfg, err)) {
            std::fprintf(stderr, "%s\n", err.c_str());
            return 2;
        }
    }
    if (dump) {
        std::fputs(dump_config(cfg).c_str(), stdout);
        return 0;
    }

    auto t0 = std::chrono::steady_clock::now();
    if (!cube) {
        ImageF img = bake_equirect(cfg, height, opt);
        if (!write_image(out, img)) {
            std::fprintf(stderr, "failed to write %s\n", out.c_str());
            return 1;
        }
        if (preview) write_preview_ppm(preview_path(out), img, previewEv);
        std::printf("wrote %s (%dx%d)", out.c_str(), img.width, img.height);
    } else {
        const char* names[6] = {"_px", "_nx", "_py", "_ny", "_pz", "_nz"};
        for (int f = 0; f < 6; ++f) {
            ImageF img = bake_cube_face(cfg, height, f, opt);
            std::string path = with_suffix(out, names[f]);
            if (!write_image(path, img)) {
                std::fprintf(stderr, "failed to write %s\n", path.c_str());
                return 1;
            }
            if (preview) write_preview_ppm(preview_path(path), img, previewEv);
        }
        std::printf("wrote 6 faces %s.. (%dx%d each)", with_suffix(out, "_px").c_str(), height, height);
    }
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf(" in %.2f s\n", secs);
    return 0;
}
