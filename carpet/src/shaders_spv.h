// SPIR-V for the shaders, embedded. build.bat regenerates src/spv/*.inc from shaders/ with the Vulkan SDK's glslc
// when it is installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_world_vert[] =
#include "spv/world.vert.inc"
;
static const uint32_t spv_world_frag[] =
#include "spv/world.frag.inc"
;
static const uint32_t spv_post_vert[] =
#include "spv/post.vert.inc"
;
static const uint32_t spv_rdp_frag[] =
#include "spv/rdp.frag.inc"
;
static const uint32_t spv_vi_frag[] =
#include "spv/vi.frag.inc"
;
