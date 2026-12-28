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
static const uint32_t spv_sky_vert[] =
#include "spv/sky.vert.inc"
;
static const uint32_t spv_sky_frag[] =
#include "spv/sky.frag.inc"
;
static const uint32_t spv_shadow_frag[] =
#include "spv/shadow.frag.inc"
;
static const uint32_t spv_grass_vert[] =
#include "spv/grass.vert.inc"
;
static const uint32_t spv_grass_frag[] =
#include "spv/grass.frag.inc"
;
static const uint32_t spv_ball_vert[] =
#include "spv/ball.vert.inc"
;
static const uint32_t spv_ball_frag[] =
#include "spv/ball.frag.inc"
;
static const uint32_t spv_boot_vert[] =
#include "spv/boot.vert.inc"
;
static const uint32_t spv_boot_frag[] =
#include "spv/boot.frag.inc"
;
static const uint32_t spv_guy_vert[] =
#include "spv/guy.vert.inc"
;
static const uint32_t spv_guy_frag[] =
#include "spv/guy.frag.inc"
;
static const uint32_t spv_bake_vert[] =
#include "spv/bake.vert.inc"
;
static const uint32_t spv_bake_frag[] =
#include "spv/bake.frag.inc"
;
static const uint32_t spv_lens_vert[] =
#include "spv/lens.vert.inc"
;
static const uint32_t spv_lens_frag[] =
#include "spv/lens.frag.inc"
;
static const uint32_t spv_glow_vert[] =
#include "spv/glow.vert.inc"
;
static const uint32_t spv_glow_frag[] =
#include "spv/glow.frag.inc"
;
static const uint32_t spv_open_comp[] =
#include "spv/open.comp.inc"
;
static const uint32_t spv_ao_frag[] =
#include "spv/ao.frag.inc"
;
static const uint32_t spv_smooth_frag[] =
#include "spv/smooth.frag.inc"
;
static const uint32_t spv_grain_frag[] =
#include "spv/grain.frag.inc"
;
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
