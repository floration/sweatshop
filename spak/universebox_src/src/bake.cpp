#include "ubx/host/bake.h"

#include <atomic>
#include <functional>
#include <thread>
#include <vector>

#include "ubx/core/sky.h"

namespace ubx {

namespace {

void parallel_rows(int height, int threads, const std::function<void(int)>& fn) {
    if (threads <= 0) threads = int(std::thread::hardware_concurrency());
    if (threads <= 0) threads = 4;
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t)
        pool.emplace_back([&] {
            for (int y = next++; y < height; y = next++) fn(y);
        });
    for (auto& th : pool) th.join();
}

}  // namespace

vec3 cube_face_dir(int face, float s, float t) {
    // s, t in [-1, 1], (s, t) = (-1, -1) at the top-left texel of the face
    vec3 d;
    switch (face) {
        case 0: d = vec3(1.0f, -t, -s); break;
        case 1: d = vec3(-1.0f, -t, s); break;
        case 2: d = vec3(s, 1.0f, t); break;
        case 3: d = vec3(s, -1.0f, -t); break;
        case 4: d = vec3(s, -t, 1.0f); break;
        default: d = vec3(-s, -t, -1.0f); break;
    }
    return normalize(d);
}

ImageF bake_equirect(const Config& cfg, int height, const BakeOptions& opt) {
    ImageF img;
    img.height = height;
    img.width = height * 2;
    img.rgb.assign(size_t(img.width) * img.height * 3, 0.0f);
    const double pixelAngle = 3.14159265358979 / height;
    const UbxParams P = pack_params(cfg, pixelAngle);
    const int ss = opt.supersample < 1 ? 1 : opt.supersample;
    parallel_rows(img.height, opt.threads, [&](int y) {
        for (int x = 0; x < img.width; ++x) {
            vec3 acc(0.0f);
            for (int sy = 0; sy < ss; ++sy)
                for (int sx = 0; sx < ss; ++sx) {
                    float u = (x + (sx + 0.5f) / ss) / img.width;
                    float v = (y + (sy + 0.5f) / ss) / img.height;
                    acc += ubx_sky_layers(P, ubx_equirect_dir(u, v), opt.layers);
                }
            acc *= 1.0f / float(ss * ss);
            float* o = img.at(x, y);
            o[0] = acc.x;
            o[1] = acc.y;
            o[2] = acc.z;
        }
    });
    return img;
}

ImageF bake_cube_face(const Config& cfg, int size, int face, const BakeOptions& opt) {
    ImageF img;
    img.width = img.height = size;
    img.rgb.assign(size_t(size) * size * 3, 0.0f);
    const double pixelAngle = 2.0 / size;  // at the face centre
    const UbxParams P = pack_params(cfg, pixelAngle);
    const int ss = opt.supersample < 1 ? 1 : opt.supersample;
    parallel_rows(size, opt.threads, [&](int y) {
        for (int x = 0; x < size; ++x) {
            vec3 acc(0.0f);
            for (int sy = 0; sy < ss; ++sy)
                for (int sx = 0; sx < ss; ++sx) {
                    float s = 2.0f * (x + (sx + 0.5f) / ss) / size - 1.0f;
                    float t = 2.0f * (y + (sy + 0.5f) / ss) / size - 1.0f;
                    acc += ubx_sky_layers(P, cube_face_dir(face, s, t), opt.layers);
                }
            acc *= 1.0f / float(ss * ss);
            float* o = img.at(x, y);
            o[0] = acc.x;
            o[1] = acc.y;
            o[2] = acc.z;
        }
    });
    return img;
}

}  // namespace ubx
