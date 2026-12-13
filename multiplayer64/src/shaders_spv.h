// SPIR-V for every shader, embedded. build.bat regenerates src/spv/*.inc from shaders/ when the Vulkan SDK's glslc is
// installed; without it the committed .inc files are used as they are.
#pragma once
#include <stdint.h>
#define SPVX(n, f) static const uint32_t spv_##n[] =
SPVX(bill_frag, 0)
#include "spv/bill.frag.inc"
;
SPVX(bill_vert, 0)
#include "spv/bill.vert.inc"
;
SPVX(fx_frag, 0)
#include "spv/fx.frag.inc"
;
SPVX(fx_vert, 0)
#include "spv/fx.vert.inc"
;
SPVX(grass_frag, 0)
#include "spv/grass.frag.inc"
;
SPVX(grass_vert, 0)
#include "spv/grass.vert.inc"
;
SPVX(mesh_frag, 0)
#include "spv/mesh.frag.inc"
;
SPVX(mesh_vert, 0)
#include "spv/mesh.vert.inc"
;
SPVX(post_frag, 0)
#include "spv/post.frag.inc"
;
SPVX(post_vert, 0)
#include "spv/post.vert.inc"
;
SPVX(sky_frag, 0)
#include "spv/sky.frag.inc"
;
SPVX(sky_vert, 0)
#include "spv/sky.vert.inc"
;
SPVX(terrain_frag, 0)
#include "spv/terrain.frag.inc"
;
SPVX(terrain_vert, 0)
#include "spv/terrain.vert.inc"
;
SPVX(ui_frag, 0)
#include "spv/ui.frag.inc"
;
SPVX(ui_vert, 0)
#include "spv/ui.vert.inc"
;
