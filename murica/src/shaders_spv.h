// SPIR-V for the two shaders, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc
// is installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_blit_vert[] =
#include "spv/blit.vert.inc"
;
static const uint32_t spv_blit_frag[] =
#include "spv/blit.frag.inc"
;
