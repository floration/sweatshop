// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_full_vert[] =
#include "spv/full.vert.inc"
;
static const uint32_t spv_world_frag[] =
#include "spv/world.frag.inc"
;
static const uint32_t spv_ent_vert[] =
#include "spv/ent.vert.inc"
;
static const uint32_t spv_ent_frag[] =
#include "spv/ent.frag.inc"
;
static const uint32_t spv_post_frag[] =
#include "spv/post.frag.inc"
;
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
static const uint32_t spv_light_comp[] =
#include "spv/light.comp.inc"
;
