// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
static const uint32_t spv_fx_frag[] =
#include "spv/fx.frag.inc"
;
static const uint32_t spv_fx_vert[] =
#include "spv/fx.vert.inc"
;
static const uint32_t spv_grass_frag[] =
#include "spv/grass.frag.inc"
;
static const uint32_t spv_grass_vert[] =
#include "spv/grass.vert.inc"
;
static const uint32_t spv_mesh_frag[] =
#include "spv/mesh.frag.inc"
;
static const uint32_t spv_mesh_vert[] =
#include "spv/mesh.vert.inc"
;
static const uint32_t spv_post_frag[] =
#include "spv/post.frag.inc"
;
static const uint32_t spv_post_vert[] =
#include "spv/post.vert.inc"
;
static const uint32_t spv_sky_frag[] =
#include "spv/sky.frag.inc"
;
static const uint32_t spv_sky_vert[] =
#include "spv/sky.vert.inc"
;
static const uint32_t spv_terrain_frag[] =
#include "spv/terrain.frag.inc"
;
static const uint32_t spv_terrain_vert[] =
#include "spv/terrain.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
