// SPIR-V for the shaders, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
#define SPV(name, file) static const uint32_t name[] =
SPV(spv_sky_vert, x)
#include "spv/sky.vert.inc"
;
SPV(spv_sky_frag, x)
#include "spv/sky.frag.inc"
;
SPV(spv_ground_vert, x)
#include "spv/ground.vert.inc"
;
SPV(spv_ground_frag, x)
#include "spv/ground.frag.inc"
;
SPV(spv_grass_vert, x)
#include "spv/grass.vert.inc"
;
SPV(spv_grass_frag, x)
#include "spv/grass.frag.inc"
;
SPV(spv_pill_vert, x)
#include "spv/pill.vert.inc"
;
SPV(spv_pill_frag, x)
#include "spv/pill.frag.inc"
;
SPV(spv_ui_vert, x)
#include "spv/ui.vert.inc"
;
SPV(spv_ui_frag, x)
#include "spv/ui.frag.inc"
;
#undef SPV
