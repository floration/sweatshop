// Minimal float-image container and dependency-free HDR writers/readers.
#pragma once
#include <string>
#include <vector>

namespace ubx {

struct ImageF {
    int width = 0;
    int height = 0;
    std::vector<float> rgb;  // width*height*3, row-major, top row first
    float* at(int x, int y) { return &rgb[(size_t(y) * width + x) * 3]; }
    const float* at(int x, int y) const { return &rgb[(size_t(y) * width + x) * 3]; }
};

// Radiance RGBE (.hdr), flat scanlines.
bool write_hdr(const std::string& path, const ImageF& img);
bool read_hdr(const std::string& path, ImageF& img, std::string& err);
// OpenEXR, uncompressed, 32-bit float R/G/B scanlines.
bool write_exr(const std::string& path, const ImageF& img);
// 8-bit tonemapped preview (binary PPM) for quick inspection: exposure in EV100.
bool write_preview_ppm(const std::string& path, const ImageF& img, float ev100);

// Writes .hdr or .exr depending on the extension.
bool write_image(const std::string& path, const ImageF& img);

}  // namespace ubx
