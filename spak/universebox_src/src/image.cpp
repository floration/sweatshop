#include "ubx/host/image.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>

#include "ubx/core/tonemap.h"

namespace ubx {

namespace {

void to_rgbe(const float* c, unsigned char* out) {
    float v = std::fmax(c[0], std::fmax(c[1], c[2]));
    if (v < 1e-32f) {
        out[0] = out[1] = out[2] = out[3] = 0;
        return;
    }
    int e;
    float m = std::frexp(v, &e) * 256.0f / v;
    out[0] = (unsigned char)std::fmax(0.0f, c[0] * m);
    out[1] = (unsigned char)std::fmax(0.0f, c[1] * m);
    out[2] = (unsigned char)std::fmax(0.0f, c[2] * m);
    out[3] = (unsigned char)(e + 128);
}

void from_rgbe(const unsigned char* in, float* c) {
    if (in[3] == 0) {
        c[0] = c[1] = c[2] = 0.0f;
        return;
    }
    float f = std::ldexp(1.0f, int(in[3]) - (128 + 8));
    c[0] = (in[0] + 0.5f) * f;
    c[1] = (in[1] + 0.5f) * f;
    c[2] = (in[2] + 0.5f) * f;
}

template <class T> void put(std::vector<unsigned char>& b, T v) {
    unsigned char tmp[sizeof(T)];
    std::memcpy(tmp, &v, sizeof(T));  // EXR is little-endian; so are all targets we build for
    b.insert(b.end(), tmp, tmp + sizeof(T));
}
void put_str(std::vector<unsigned char>& b, const char* s) { b.insert(b.end(), s, s + std::strlen(s) + 1); }
void attr(std::vector<unsigned char>& b, const char* name, const char* type, int32_t size) {
    put_str(b, name);
    put_str(b, type);
    put<int32_t>(b, size);
}

}  // namespace

bool write_hdr(const std::string& path, const ImageF& img) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f << "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\nEXPOSURE=1.0\n\n";
    f << "-Y " << img.height << " +X " << img.width << "\n";
    std::vector<unsigned char> row(size_t(img.width) * 4);
    for (int y = 0; y < img.height; ++y) {
        for (int x = 0; x < img.width; ++x) to_rgbe(img.at(x, y), &row[size_t(x) * 4]);
        f.write(reinterpret_cast<const char*>(row.data()), std::streamsize(row.size()));
    }
    return bool(f);
}

bool read_hdr(const std::string& path, ImageF& img, std::string& err) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        err = "cannot open " + path;
        return false;
    }
    std::string line;
    bool format = false;
    while (std::getline(f, line) && !line.empty())
        if (line.rfind("FORMAT=32-bit_rle_rgbe", 0) == 0) format = true;
    if (!format) {
        err = path + ": not an RGBE file";
        return false;
    }
    if (!std::getline(f, line) || std::sscanf(line.c_str(), "-Y %d +X %d", &img.height, &img.width) != 2) {
        err = path + ": unsupported resolution line";
        return false;
    }
    img.rgb.assign(size_t(img.width) * img.height * 3, 0.0f);
    std::vector<unsigned char> row(size_t(img.width) * 4);
    for (int y = 0; y < img.height; ++y) {
        unsigned char hdr[4];
        f.read(reinterpret_cast<char*>(hdr), 4);
        if (!f) {
            err = path + ": truncated";
            return false;
        }
        if (img.width >= 8 && img.width < 32768 && hdr[0] == 2 && hdr[1] == 2 && ((hdr[2] << 8) | hdr[3]) == img.width) {
            // new-style RLE: each channel separately
            for (int ch = 0; ch < 4; ++ch) {
                int x = 0;
                while (x < img.width) {
                    int count = f.get();
                    if (count > 128) {
                        count -= 128;
                        int v = f.get();
                        for (int i = 0; i < count && x < img.width; ++i) row[size_t(x++) * 4 + ch] = (unsigned char)v;
                    } else {
                        for (int i = 0; i < count && x < img.width; ++i) row[size_t(x++) * 4 + ch] = (unsigned char)f.get();
                    }
                }
            }
        } else {
            std::memcpy(row.data(), hdr, 4);
            f.read(reinterpret_cast<char*>(row.data() + 4), std::streamsize(row.size() - 4));
        }
        if (!f) {
            err = path + ": truncated";
            return false;
        }
        for (int x = 0; x < img.width; ++x) from_rgbe(&row[size_t(x) * 4], img.at(x, y));
    }
    return true;
}

bool write_exr(const std::string& path, const ImageF& img) {
    std::vector<unsigned char> b;
    put<uint32_t>(b, 20000630u);  // magic 0x762f3101
    put<uint32_t>(b, 2u);         // version 2, scanline, no flags

    attr(b, "channels", "chlist", 3 * (2 + 16) + 1);
    for (const char* ch : {"B", "G", "R"}) {
        put_str(b, ch);
        put<int32_t>(b, 2);  // FLOAT
        put<uint8_t>(b, 0);  // pLinear
        put<uint8_t>(b, 0);
        put<uint8_t>(b, 0);
        put<uint8_t>(b, 0);
        put<int32_t>(b, 1);
        put<int32_t>(b, 1);
    }
    put<uint8_t>(b, 0);
    attr(b, "compression", "compression", 1);
    put<uint8_t>(b, 0);
    attr(b, "dataWindow", "box2i", 16);
    put<int32_t>(b, 0);
    put<int32_t>(b, 0);
    put<int32_t>(b, img.width - 1);
    put<int32_t>(b, img.height - 1);
    attr(b, "displayWindow", "box2i", 16);
    put<int32_t>(b, 0);
    put<int32_t>(b, 0);
    put<int32_t>(b, img.width - 1);
    put<int32_t>(b, img.height - 1);
    attr(b, "lineOrder", "lineOrder", 1);
    put<uint8_t>(b, 0);
    attr(b, "pixelAspectRatio", "float", 4);
    put<float>(b, 1.0f);
    attr(b, "screenWindowCenter", "v2f", 8);
    put<float>(b, 0.0f);
    put<float>(b, 0.0f);
    attr(b, "screenWindowWidth", "float", 4);
    put<float>(b, 1.0f);
    put<uint8_t>(b, 0);  // end of header

    const uint64_t lineBytes = uint64_t(img.width) * 3 * 4;
    const uint64_t tableStart = b.size();
    const uint64_t dataStart = tableStart + uint64_t(img.height) * 8;
    for (int y = 0; y < img.height; ++y) put<uint64_t>(b, dataStart + uint64_t(y) * (8 + lineBytes));
    for (int y = 0; y < img.height; ++y) {
        put<int32_t>(b, y);
        put<int32_t>(b, int32_t(lineBytes));
        for (int ch = 2; ch >= 0; --ch)  // B, G, R
            for (int x = 0; x < img.width; ++x) put<float>(b, img.at(x, y)[ch]);
    }
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
    return bool(f);
}

bool write_preview_ppm(const std::string& path, const ImageF& img, float ev100) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f << "P6\n" << img.width << " " << img.height << "\n255\n";
    std::vector<unsigned char> row(size_t(img.width) * 3);
    for (int y = 0; y < img.height; ++y) {
        for (int x = 0; x < img.width; ++x) {
            const float* c = img.at(x, y);
            vec3 o = ubx_srgb_encode(ubx_tonemap(vec3(c[0], c[1], c[2]), ev100));
            row[size_t(x) * 3 + 0] = (unsigned char)(o.x * 255.0f + 0.5f);
            row[size_t(x) * 3 + 1] = (unsigned char)(o.y * 255.0f + 0.5f);
            row[size_t(x) * 3 + 2] = (unsigned char)(o.z * 255.0f + 0.5f);
        }
        f.write(reinterpret_cast<const char*>(row.data()), std::streamsize(row.size()));
    }
    return bool(f);
}

bool write_image(const std::string& path, const ImageF& img) {
    auto ends = [&](const char* ext) {
        size_t n = std::strlen(ext);
        return path.size() >= n && path.compare(path.size() - n, n, ext) == 0;
    };
    if (ends(".exr")) return write_exr(path, img);
    if (ends(".ppm")) return write_preview_ppm(path, img, 0.0f);
    return write_hdr(path, img);
}

}  // namespace ubx
