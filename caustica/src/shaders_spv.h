// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_flat_vert[] =
#include "spv/flat.vert.inc"
;
static const uint32_t spv_flat_frag[] =
#include "spv/flat.frag.inc"
;
static const uint32_t spv_comp_vert[] =
#include "spv/comp.vert.inc"
;
static const uint32_t spv_comp_frag[] =
#include "spv/comp.frag.inc"
;
