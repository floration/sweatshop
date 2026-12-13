// SPIR-V for the shaders, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_mesh_vert[] =
#include "spv/mesh.vert.inc"
;
static const uint32_t spv_mesh_frag[] =
#include "spv/mesh.frag.inc"
;
static const uint32_t spv_sky_vert[] =
#include "spv/sky.vert.inc"
;
static const uint32_t spv_sky_frag[] =
#include "spv/sky.frag.inc"
;
