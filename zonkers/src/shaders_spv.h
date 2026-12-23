// shaders_spv.h - the compiled shaders. build.bat writes src/spv/*.inc from shaders/ when the Vulkan SDK is installed.
#pragma once
#include <stdint.h>
#define SHADER(name, file) \
    static const uint32_t spv_##name[] =
SHADER(mesh_vert, )
#include "spv/mesh.vert.inc"
;
SHADER(mesh_frag, )
#include "spv/mesh.frag.inc"
;
SHADER(shadow_vert, )
#include "spv/shadow.vert.inc"
;
SHADER(shadow_frag, )
#include "spv/shadow.frag.inc"
;
SHADER(terrain_vert, )
#include "spv/terrain.vert.inc"
;
SHADER(terrain_frag, )
#include "spv/terrain.frag.inc"
;
SHADER(grass_vert, )
#include "spv/grass.vert.inc"
;
SHADER(grass_frag, )
#include "spv/grass.frag.inc"
;
SHADER(sky_vert, )
#include "spv/sky.vert.inc"
;
SHADER(sky_frag, )
#include "spv/sky.frag.inc"
;
SHADER(fx_vert, )
#include "spv/fx.vert.inc"
;
SHADER(fx_frag, )
#include "spv/fx.frag.inc"
;
SHADER(post_vert, )
#include "spv/post.vert.inc"
;
SHADER(post_frag, )
#include "spv/post.frag.inc"
;
SHADER(ui_vert, )
#include "spv/ui.vert.inc"
;
SHADER(ui_frag, )
#include "spv/ui.frag.inc"
;
