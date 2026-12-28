// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is there.
#pragma once
#include <stdint.h>
static const uint32_t spv_box_vert[] =
#include "spv/box.vert.inc"
;
static const uint32_t spv_box_frag[] =
#include "spv/box.frag.inc"
;
static const uint32_t spv_boxin_frag[] =
#include "spv/boxin.frag.inc"
;
static const uint32_t spv_boxshadow_vert[] =
#include "spv/boxshadow.vert.inc"
;
static const uint32_t spv_mesh_vert[] =
#include "spv/mesh.vert.inc"
;
static const uint32_t spv_mesh_frag[] =
#include "spv/mesh.frag.inc"
;
static const uint32_t spv_full_vert[] =
#include "spv/full.vert.inc"
;
static const uint32_t spv_sky_frag[] =
#include "spv/sky.frag.inc"
;
static const uint32_t spv_clouds_frag[] =
#include "spv/clouds.frag.inc"
;
static const uint32_t spv_taa_frag[] =
#include "spv/taa.frag.inc"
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
