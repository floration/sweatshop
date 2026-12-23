// CPU reference bakers. They call exactly the same core functions as the GPU.
#pragma once
#include "../core/params.h"
#include "config.h"
#include "image.h"

namespace ubx {

struct BakeOptions {
    int threads = 0;        // 0 = hardware concurrency
    uint32_t layers = 31u;  // UBX_LAYER_* mask
    int supersample = 1;    // NxN stratified samples per pixel
};

// Equirectangular (lat-long) environment, width = 2 * height.
ImageF bake_equirect(const Config& cfg, int height, const BakeOptions& opt);

// One cube face, Vulkan/GL convention: face 0..5 = +X -X +Y -Y +Z -Z.
ImageF bake_cube_face(const Config& cfg, int size, int face, const BakeOptions& opt);

// Direction of the centre of pixel (x, y) on a cube face.
vec3 cube_face_dir(int face, float s, float t);

}  // namespace ubx
