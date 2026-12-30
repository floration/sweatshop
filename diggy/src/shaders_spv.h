// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is there.
#pragma once
#include <stdint.h>
static const uint32_t spv_world_vert[] =
#include "spv/world.vert.inc"
;
static const uint32_t spv_world_frag[] =
#include "spv/world.frag.inc"
;
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
static const uint32_t spv_inst_vert[] =
#include "spv/inst.vert.inc"
;
static const uint32_t spv_smoke_frag[] =
#include "spv/smoke.frag.inc"
;
