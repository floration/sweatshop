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
static const uint32_t spv_shadow_vert[] =
#include "spv/shadow.vert.inc"
;
static const uint32_t spv_shadow_frag[] =
#include "spv/shadow.frag.inc"
;
static const uint32_t spv_fx_frag[] =
#include "spv/fx.frag.inc"
;
static const uint32_t spv_gem_vert[] =
#include "spv/gem.vert.inc"
;
static const uint32_t spv_gem_frag[] =
#include "spv/gem.frag.inc"
;
static const uint32_t spv_trace_frag[] =
#include "spv/trace.frag.inc"
;
static const uint32_t spv_trace_ref_frag[] =
#include "spv/trace_ref.frag.inc"
;
static const uint32_t spv_room_frag[] =
#include "spv/room.frag.inc"
;
static const uint32_t spv_guide_frag[] =
#include "spv/guide.frag.inc"
;
static const uint32_t spv_smooth_frag[] =
#include "spv/smooth.frag.inc"
;
static const uint32_t spv_real_frag[] =
#include "spv/real.frag.inc"
;
static const uint32_t spv_photon_vert[] =
#include "spv/photon.vert.inc"
;
static const uint32_t spv_photon_frag[] =
#include "spv/photon.frag.inc"
;
static const uint32_t spv_table_frag[] =
#include "spv/table.frag.inc"
;
static const uint32_t spv_post_vert[] =
#include "spv/post.vert.inc"
;
static const uint32_t spv_sky_frag[] =
#include "spv/sky.frag.inc"
;
static const uint32_t spv_bloom_frag[] =
#include "spv/bloom.frag.inc"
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
