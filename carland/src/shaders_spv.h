// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_world_vert[] =
#include "spv/world.vert.inc"
;
static const uint32_t spv_world_frag[] =
#include "spv/world.frag.inc"
;
static const uint32_t spv_cars_frag[] =
#include "spv/cars.frag.inc"
;
static const uint32_t spv_glow_vert[] =
#include "spv/glow.vert.inc"
;
static const uint32_t spv_glow_frag[] =
#include "spv/glow.frag.inc"
;
static const uint32_t spv_sky_vert[] =
#include "spv/sky.vert.inc"
;
static const uint32_t spv_sky_frag[] =
#include "spv/sky.frag.inc"
;
static const uint32_t spv_shadow_vert[] =
#include "spv/shadow.vert.inc"
;
static const uint32_t spv_shadow_frag[] =
#include "spv/shadow.frag.inc"
;
static const uint32_t spv_post_vert[] =
#include "spv/post.vert.inc"
;
static const uint32_t spv_down_frag[] =
#include "spv/down.frag.inc"
;
static const uint32_t spv_post_frag[] =
#include "spv/post.frag.inc"
;
static const uint32_t spv_rdp_frag[] =
#include "spv/rdp.frag.inc"
;
static const uint32_t spv_vi_frag[] =
#include "spv/vi.frag.inc"
;
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
