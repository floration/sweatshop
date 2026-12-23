// shaders_spv.h - the compiled shaders, baked into the exe. build.bat regenerates src\spv from shaders\.
#pragma once
#include <cstdint>
#define SHADER(n, f) static const uint32_t spv_##n[] =
SHADER(init_comp, 0)
#include "spv/init.comp.inc"
;
SHADER(stroke_comp, 0)
#include "spv/stroke.comp.inc"
;
SHADER(brush_comp, 0)
#include "spv/brush.comp.inc"
;
SHADER(craft_comp, 0)
#include "spv/craft.comp.inc"
;
SHADER(warp_comp, 0)
#include "spv/warp.comp.inc"
;
SHADER(hair_comp, 0)
#include "spv/hair.comp.inc"
;
SHADER(flow_comp, 0)
#include "spv/flow.comp.inc"
;
SHADER(dry_comp, 0)
#include "spv/dry.comp.inc"
;
SHADER(resolve_comp, 0)
#include "spv/resolve.comp.inc"
;
SHADER(full_vert, 0)
#include "spv/full.vert.inc"
;
SHADER(view_frag, 0)
#include "spv/view.frag.inc"
;
SHADER(room_frag, 0)
#include "spv/room.frag.inc"
;
SHADER(lens_frag, 0)
#include "spv/lens.frag.inc"
;
SHADER(optics_frag, 0)
#include "spv/optics.frag.inc"
;
SHADER(glow_frag, 0)
#include "spv/glow.frag.inc"
;
SHADER(develop_frag, 0)
#include "spv/develop.frag.inc"
;
SHADER(ui_vert, 0)
#include "spv/ui.vert.inc"
;
SHADER(ui_frag, 0)
#include "spv/ui.frag.inc"
;
