// SPIR-V for the two shader pairs, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's
// glslc is installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_scene_vert[] =
#include "spv/scene.vert.inc"
;
static const uint32_t spv_scene_frag[] =
#include "spv/scene.frag.inc"
;
static const uint32_t spv_hud_vert[] =
#include "spv/hud.vert.inc"
;
static const uint32_t spv_hud_frag[] =
#include "spv/hud.frag.inc"
;
