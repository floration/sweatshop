// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK is installed.
#pragma once
#include <stdint.h>
static const uint32_t spv_full_vert[] =
#include "spv/full.vert.inc"
;
static const uint32_t spv_sky_frag[] =
#include "spv/sky.frag.inc"
;
static const uint32_t spv_mesh_vert[] =
#include "spv/mesh.vert.inc"
;
static const uint32_t spv_mesh_frag[] =
#include "spv/mesh.frag.inc"
;
static const uint32_t spv_leaf_vert[] =
#include "spv/leaf.vert.inc"
;
static const uint32_t spv_leaf_frag[] =
#include "spv/leaf.frag.inc"
;
static const uint32_t spv_shadow_vert[] =
#include "spv/shadow.vert.inc"
;
static const uint32_t spv_shadow_frag[] =
#include "spv/shadow.frag.inc"
;
static const uint32_t spv_air_frag[] =
#include "spv/air.frag.inc"
;
static const uint32_t spv_comp_frag[] =
#include "spv/comp.frag.inc"
;
static const uint32_t spv_bloom_frag[] =
#include "spv/bloom.frag.inc"
;
static const uint32_t spv_post_frag[] =
#include "spv/post.frag.inc"
;
static const uint32_t spv_fx_vert[] =
#include "spv/fx.vert.inc"
;
static const uint32_t spv_fx_frag[] =
#include "spv/fx.frag.inc"
;
static const uint32_t spv_glow_vert[] =
#include "spv/glow.vert.inc"
;
static const uint32_t spv_glow_frag[] =
#include "spv/glow.frag.inc"
;
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
