// SPIR-V for the shape shaders, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's
// glslc is installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_shape_vert[] =
#include "spv/shape.vert.inc"
;
static const uint32_t spv_shape_frag[] =
#include "spv/shape.frag.inc"
;
