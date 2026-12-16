// SPIR-V for both shaders, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc
// is installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_sprite_vert[] =
#include "spv/sprite.vert.inc"
;
static const uint32_t spv_sprite_frag[] =
#include "spv/sprite.frag.inc"
;
