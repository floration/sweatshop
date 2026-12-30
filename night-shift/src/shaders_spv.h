// shaders_spv.h - the compiled shaders, written by build.bat into src\spv.
#pragma once
#include <stdint.h>
static const uint32_t spv_scene_vert[] =
#include "spv/scene.vert.inc"
;
static const uint32_t spv_scene_frag[] =
#include "spv/scene.frag.inc"
;
static const uint32_t spv_none_frag[] =
#include "spv/none.frag.inc"
;
static const uint32_t spv_full_vert[] =
#include "spv/full.vert.inc"
;
static const uint32_t spv_post_frag[] =
#include "spv/post.frag.inc"
;
static const uint32_t spv_ao_frag[] =
#include "spv/ao.frag.inc"
;
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
